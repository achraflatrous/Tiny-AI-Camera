#include "mesh.h"
#include "config.h"

#if ENABLE_MESH
#include <WiFi.h>
#include <esp_now.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

static const uint8_t BROADCAST_MAC[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
static QueueHandle_t mesh_rx_queue = nullptr;

// Callback appelé dans le contexte Wi-Fi/ESP-NOW à la réception d'un message
static void on_data_recv(const uint8_t *mac, const uint8_t *incoming_data, int len) {
    if (len != sizeof(MeshMessage) || mesh_rx_queue == nullptr) return;
    MeshMessage msg;
    memcpy(&msg, incoming_data, sizeof(MeshMessage));
    // Ignorer nos propres broadcasts (en cas d'écho local)
    if (msg.node_id == NODE_ID) return;
    xQueueSend(mesh_rx_queue, &msg, 0); // non bloquant : on perd le message si file pleine
}

static void on_data_sent(const uint8_t *mac, esp_now_send_status_t status) {
    // Optionnel : log en cas d'échec d'envoi (pas critique, broadcast "best effort")
    if (status != ESP_NOW_SEND_SUCCESS) {
        Serial.println("[MESH] Echec envoi broadcast");
    }
}

bool mesh_init() {
    mesh_rx_queue = xQueueCreate(MESH_RX_QUEUE_LEN, sizeof(MeshMessage));
    if (mesh_rx_queue == nullptr) {
        Serial.println("[MESH] Echec creation file reception");
        return false;
    }

    // Mode station SANS connexion à un point d'accès : le radio Wi-Fi est
    // utilisé uniquement pour l'ESP-NOW, aucune requête Internet possible.
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();

    if (esp_now_init() != ESP_OK) {
        Serial.println("[MESH] Echec init ESP-NOW");
        return false;
    }

    esp_now_register_recv_cb(on_data_recv);
    esp_now_register_send_cb(on_data_sent);

    esp_now_peer_info_t peer_info = {};
    memcpy(peer_info.peer_addr, BROADCAST_MAC, 6);
    peer_info.channel = 0;
    peer_info.encrypt = false;
    if (esp_now_add_peer(&peer_info) != ESP_OK) {
        Serial.println("[MESH] Echec ajout peer broadcast");
        return false;
    }

    Serial.printf("[MESH] Pret (node_id=%d)\n", NODE_ID);
    return true;
}

void mesh_broadcast(SafetyState state) {
    MeshMessage msg;
    msg.node_id = NODE_ID;
    msg.state = (uint8_t)state;
    msg.uptime_ms = millis();
    esp_now_send(BROADCAST_MAC, (uint8_t *)&msg, sizeof(msg));
}

bool mesh_receive(MeshMessage *out) {
    if (mesh_rx_queue == nullptr) return false;
    return xQueueReceive(mesh_rx_queue, out, 0) == pdTRUE;
}

#else // ENABLE_MESH == 0

bool mesh_init() { return false; }
void mesh_broadcast(SafetyState) {}
bool mesh_receive(MeshMessage *) { return false; }

#endif

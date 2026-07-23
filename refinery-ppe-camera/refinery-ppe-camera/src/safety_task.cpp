#include "safety_task.h"
#include "safety_event.h"
#include "alert.h"
#include "sd_log.h"
#include "mesh.h"
#include "config.h"

// Priorité : feu > fumée > téléphone > EPI. Feu et fumée sont signalés
// même en l'absence de personne dans le cadre.
static SafetyState evaluate_safety(const SafetyEvent &e) {
    if (e.fire_detected) return SafetyState::FIRE_ALERT;
    if (e.smoke_detected) return SafetyState::SMOKE_ALERT;
    if (!e.person_present) return SafetyState::IDLE;
    if (e.phone_detected) return SafetyState::PHONE_ALERT;
    return (e.helmet_ok && e.vest_ok) ? SafetyState::OK : SafetyState::ALERT;
}

static void safety_task_fn(void *pvParameters) {
    QueueHandle_t vision_queue = (QueueHandle_t)pvParameters;

    alert_init();
    bool sd_ok = sd_log_init();
    bool mesh_ok = mesh_init();

    Serial.println("[SAFETY] Tache demarree sur le coeur " + String(xPortGetCoreID()) +
                    " (sd=" + String(sd_ok) + ", mesh=" + String(mesh_ok) + ")");

    SafetyState last_raw_state = SafetyState::IDLE;
    SafetyState applied_state = SafetyState::IDLE;
    int same_state_count = 0;

    SafetyEvent evt;

    for (;;) {
        // Attente bloquante : cette tâche ne consomme le cœur que quand une
        // nouvelle frame est disponible (pas de polling actif).
        if (xQueueReceive(vision_queue, &evt, pdMS_TO_TICKS(500)) == pdTRUE) {
            SafetyState raw_state = evaluate_safety(evt);

            if (raw_state == last_raw_state) {
                same_state_count++;
            } else {
                last_raw_state = raw_state;
                same_state_count = 1;
            }

            SafetyState previous_applied = applied_state;

            if (!alert_state_is_critical(raw_state)) {
                applied_state = raw_state;
            } else if (same_state_count >= alert_state_confirm_frames(raw_state)) {
                applied_state = raw_state;
            }
            // sinon : conserve l'état précédent en attendant confirmation

            alert_apply(applied_state);

            // Ne logguer/diffuser qu'au changement d'état confirmé — évite de
            // saturer la SD et le mesh à chaque frame.
            if (applied_state != previous_applied) {
                sd_log_event(applied_state, evt.fire_detected, evt.smoke_detected,
                             evt.phone_detected, evt.helmet_ok, evt.vest_ok);

                if (alert_state_is_critical(applied_state)) {
                    mesh_broadcast(applied_state);
                }

                Serial.printf("[SAFETY] etat=%d personne=%d casque=%d gilet=%d "
                              "telephone=%d fumee=%d feu=%d\n",
                              (int)applied_state, evt.person_present, evt.helmet_ok,
                              evt.vest_ok, evt.phone_detected, evt.smoke_detected,
                              evt.fire_detected);
            }
        }

        // Draine les messages reçus des caméras voisines (non bloquant) :
        // une alerte feu/fumée signalée par un nœud voisin est journalisée
        // ici aussi, même si cette caméra ne voit pas encore le foyer.
        MeshMessage neighbor_msg;
        while (mesh_receive(&neighbor_msg)) {
            Serial.printf("[MESH] Alerte voisine node=%d etat=%d (uptime=%lu)\n",
                          neighbor_msg.node_id, neighbor_msg.state,
                          (unsigned long)neighbor_msg.uptime_ms);
        }
    }
}

void safety_task_start(QueueHandle_t vision_queue) {
    // Cœur 0 (PRO_CPU) : alerte, logs SD, radio ESP-NOW — travail léger mais
    // qui ne doit jamais être retardé par la charge de calcul de la vision.
    xTaskCreatePinnedToCore(
        safety_task_fn,
        "safety_task",
        8192,
        (void *)vision_queue,
        1,      // priorité normale : suffisante, la donnée arrive par événement
        nullptr,
        0       // cœur 0 (PRO_CPU)
    );
}

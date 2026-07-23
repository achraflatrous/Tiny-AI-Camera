/*
 * Tiny AI Camera — Raffinerie (V4)
 * ESP32-CAM (AI-Thinker) — architecture temps réel à 2 tâches FreeRTOS,
 * une par cœur :
 *
 *   Cœur 1 (APP_CPU) — vision_task : capture caméra + inférence FOMO
 *                       (casque/gilet/téléphone) + heuristique fumée/feu.
 *                       Charge de calcul lourde, isolée sur son propre cœur.
 *
 *   Cœur 0 (PRO_CPU) — safety_task : lit les résultats de vision_task via
 *                       une file FreeRTOS, applique l'hystérésis anti
 *                       faux-positif, pilote l'alerte locale, journalise
 *                       sur SD et diffuse en mesh ESP-NOW vers les caméras
 *                       voisines. Travail léger, jamais bloqué par le calcul.
 *
 * 100% offline : aucune des deux tâches ne requiert de connexion Internet.
 * Le mesh ESP-NOW est une liaison radio directe caméra-à-caméra, sans
 * routeur ni cloud.
 *
 * Prérequis :
 *   - Modèle FOMO entraîné et exporté depuis Edge Impulse Studio
 *     (bibliothèque Arduino) copiée dans lib/ — voir model/README.md.
 *   - Configurer NODE_ID (identifiant unique par caméra) et les modules
 *     optionnels (ENABLE_SD_LOGGING, ENABLE_MESH) dans src/config.h.
 */
#include <Arduino.h>
#include "vision_task.h"
#include "safety_task.h"

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("Tiny AI Camera - Raffinerie (V4) - demarrage");
    Serial.println("Architecture 2 taches / 2 coeurs FreeRTOS");

    QueueHandle_t vision_queue = vision_task_start();
    if (vision_queue == nullptr) {
        Serial.println("Echec demarrage vision_task - arret.");
        return;
    }

    safety_task_start(vision_queue);

    // setup()/loop() tournent eux-mêmes dans une tâche FreeRTOS (loopTask,
    // cœur 1 par défaut sur l'Arduino core ESP32) : on la libère puisque
    // tout le travail est désormais fait par les deux tâches dédiées.
    vTaskDelete(nullptr);
}

void loop() {
    // Inutilisé : voir setup() (vTaskDelete supprime cette tâche au boot).
}

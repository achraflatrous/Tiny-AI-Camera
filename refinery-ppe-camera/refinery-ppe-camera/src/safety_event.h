#pragma once
#include <Arduino.h>

// Résultat brut d'une frame, produit par vision_task (cœur 1) et consommé
// par safety_task (cœur 0) via une file FreeRTOS.
struct SafetyEvent {
    bool person_present;
    bool helmet_ok;
    bool vest_ok;
    bool phone_detected;
    bool fire_detected;
    bool smoke_detected;
    uint32_t frame_ms; // millis() au moment de la capture
};

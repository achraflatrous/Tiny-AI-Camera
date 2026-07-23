#pragma once
#include <Arduino.h>
#include "config.h"

enum class SafetyState {
    IDLE,          // personne non détectée, rien d'anormal
    OK,            // casque + gilet détectés
    ALERT,         // casque ou gilet manquant
    PHONE_ALERT,   // téléphone détecté en zone interdite
    SMOKE_ALERT,   // voile de fumée détecté
    FIRE_ALERT     // flamme détectée — priorité maximale
};

void alert_init();
void alert_apply(SafetyState state);

// Un état "critique" doit être confirmé sur plusieurs frames avant application ;
// OK/IDLE s'appliquent immédiatement (retour rapide à la normale).
bool alert_state_is_critical(SafetyState state);
int  alert_state_confirm_frames(SafetyState state);

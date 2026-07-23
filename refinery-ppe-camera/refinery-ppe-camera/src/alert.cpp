#include "alert.h"

// Applique l'état électrique à une LED, en tenant compte du sens actif
static inline void set_led(int pin, bool on) {
#if defined(LED_STATUS_ACTIVE_LOW) && LED_STATUS_ACTIVE_LOW
    digitalWrite(pin, on ? LOW : HIGH);
#else
    digitalWrite(pin, on ? HIGH : LOW);
#endif
}

void alert_init() {
#if BUZZER_AVAILABLE
    pinMode(LED_OK_PIN, OUTPUT);
    pinMode(LED_ALERT_PIN, OUTPUT);
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(LED_OK_PIN, LOW);
    digitalWrite(LED_ALERT_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);
#else
    pinMode(LED_STATUS_PIN, OUTPUT);
    set_led(LED_STATUS_PIN, false);
#endif
}

#if BUZZER_AVAILABLE
// --- Mode complet : 2 LEDs + buzzer (ENABLE_SD_LOGGING=0) ---
void alert_apply(SafetyState state) {
    switch (state) {
        case SafetyState::IDLE:
            digitalWrite(LED_OK_PIN, LOW);
            digitalWrite(LED_ALERT_PIN, LOW);
            digitalWrite(BUZZER_PIN, LOW);
            break;
        case SafetyState::OK:
            digitalWrite(LED_OK_PIN, HIGH);
            digitalWrite(LED_ALERT_PIN, LOW);
            digitalWrite(BUZZER_PIN, LOW);
            break;
        case SafetyState::ALERT:
            digitalWrite(LED_OK_PIN, LOW);
            digitalWrite(LED_ALERT_PIN, HIGH);
            digitalWrite(BUZZER_PIN, HIGH);
            break;
        case SafetyState::PHONE_ALERT: {
            digitalWrite(LED_OK_PIN, LOW);
            bool pulse_on = (millis() / 300) % 2 == 0;
            digitalWrite(LED_ALERT_PIN, pulse_on ? HIGH : LOW);
            digitalWrite(BUZZER_PIN, pulse_on ? HIGH : LOW);
            break;
        }
        case SafetyState::SMOKE_ALERT: {
            digitalWrite(LED_OK_PIN, LOW);
            bool pulse_on = (millis() / 700) % 2 == 0;
            digitalWrite(LED_ALERT_PIN, pulse_on ? HIGH : LOW);
            digitalWrite(BUZZER_PIN, pulse_on ? HIGH : LOW);
            break;
        }
        case SafetyState::FIRE_ALERT: {
            digitalWrite(LED_OK_PIN, LOW);
            bool pulse_on = (millis() / 120) % 2 == 0;
            digitalWrite(LED_ALERT_PIN, pulse_on ? HIGH : LOW);
            digitalWrite(BUZZER_PIN, pulse_on ? HIGH : LOW);
            break;
        }
    }
}
#else
// --- Mode replié : 1 seule LED (ENABLE_SD_LOGGING=1, GPIO12-14 pris par la SD) ---
// Distinction des états par motif de clignotement (période en ms).
void alert_apply(SafetyState state) {
    switch (state) {
        case SafetyState::IDLE:
            set_led(LED_STATUS_PIN, false);
            break;
        case SafetyState::OK:
            set_led(LED_STATUS_PIN, true); // fixe
            break;
        case SafetyState::ALERT: {
            bool on = (millis() / 500) % 2 == 0; // clignotement lent
            set_led(LED_STATUS_PIN, on);
            break;
        }
        case SafetyState::PHONE_ALERT: {
            bool on = (millis() / 300) % 2 == 0; // clignotement moyen
            set_led(LED_STATUS_PIN, on);
            break;
        }
        case SafetyState::SMOKE_ALERT: {
            // deux courtes pulsations puis pause : motif distinct
            uint32_t t = millis() % 1400;
            bool on = (t < 150) || (t >= 250 && t < 400);
            set_led(LED_STATUS_PIN, on);
            break;
        }
        case SafetyState::FIRE_ALERT: {
            bool on = (millis() / 100) % 2 == 0; // clignotement très rapide
            set_led(LED_STATUS_PIN, on);
            break;
        }
    }
}
#endif

bool alert_state_is_critical(SafetyState state) {
    return state != SafetyState::OK && state != SafetyState::IDLE;
}

int alert_state_confirm_frames(SafetyState state) {
    return (state == SafetyState::FIRE_ALERT) ? FIRE_CONFIRM_FRAMES : ALERT_CONFIRM_FRAMES;
}

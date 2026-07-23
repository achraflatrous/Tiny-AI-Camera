#pragma once

// ============================================================
// Config V4 — identité du nœud, activation des modules optionnels
// ============================================================

// Identifiant du nœud caméra (1 à 254), utile en mesh multi-caméras.
// À changer manuellement pour chaque caméra flashée.
#define NODE_ID 1

// Active/désactive les modules optionnels par compilation
// (utile pour un premier flash de test sans carte SD ni mesh).
#define ENABLE_SD_LOGGING 1
#define ENABLE_MESH 1

// ============================================================
// ⚠️ Contrainte matérielle réelle sur l'AI-Thinker ESP32-CAM :
// la carte SD (SD_MMC, mode 1 bit) utilise GPIO 2, 4, 12, 13, 14, 15.
// Ces broches chevauchent les GPIO 12/13/14 utilisées en V1-V3 pour
// les LEDs/buzzer. Si ENABLE_SD_LOGGING=1, l'alerte locale ne peut
// donc PLUS utiliser GPIO 12/13/14 : elle est repliée sur la LED rouge
// embarquée (GPIO33, sortie uniquement, active à l'état bas) et le
// buzzer est désactivé sur ce mode. Vérifie le brochage exact de ton
// clone de carte au multimètre avant de câbler quoi que ce soit.
// ============================================================
#if ENABLE_SD_LOGGING
    #define LED_STATUS_PIN 33   // LED rouge embarquée AI-Thinker (active LOW)
    #define LED_STATUS_ACTIVE_LOW 1
    #define BUZZER_AVAILABLE 0
#else
    #define LED_OK_PIN     12
    #define LED_ALERT_PIN  13
    #define BUZZER_PIN     14
    #define BUZZER_AVAILABLE 1
#endif

// Broches SD_MMC (1 bit) — AI-Thinker ESP32-CAM
#define SD_MMC_CLK_PIN 14
#define SD_MMC_CMD_PIN 15
#define SD_MMC_D0_PIN   2

// File vision->safety : longueur 1, utilisée en mode "overwrite" (le cœur
// sécurité lit toujours la dernière frame analysée, jamais un backlog).
#define VISION_QUEUE_LEN 1
#define MESH_RX_QUEUE_LEN 8

// Anti faux-positif (repris de V1-V3)
#define ALERT_CONFIRM_FRAMES 3
#define FIRE_CONFIRM_FRAMES 2

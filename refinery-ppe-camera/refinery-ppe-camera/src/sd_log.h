#pragma once
#include <Arduino.h>
#include "alert.h"

// Initialise la carte SD (SD_MMC, 1 bit). Retourne false si absente/échec —
// le système continue de fonctionner sans logs plutôt que de bloquer.
bool sd_log_init();

// Ajoute une ligne CSV horodatée (uptime ms, pas d'heure murale : pas de
// synchronisation réseau possible en usage 100% offline).
void sd_log_event(SafetyState state, bool fire, bool smoke, bool phone,
                   bool helmet_ok, bool vest_ok);

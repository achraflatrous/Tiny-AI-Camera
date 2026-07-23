#include "sd_log.h"
#include "config.h"

#if ENABLE_SD_LOGGING
#include "FS.h"
#include "SD_MMC.h"

static bool sd_ready = false;
static const char *LOG_PATH = "/refinery_log.csv";

bool sd_log_init() {
#if ENABLE_SD_LOGGING
    SD_MMC.setPins(SD_MMC_CLK_PIN, SD_MMC_CMD_PIN, SD_MMC_D0_PIN);
    if (!SD_MMC.begin("/sdcard", true /* mode 1 bit */)) {
        Serial.println("[SD] Carte absente ou init echouee - logs desactives.");
        sd_ready = false;
        return false;
    }

    if (!SD_MMC.exists(LOG_PATH)) {
        File f = SD_MMC.open(LOG_PATH, FILE_WRITE);
        if (f) {
            f.println("uptime_ms,node_id,etat,feu,fumee,telephone,casque,gilet");
            f.close();
        }
    }
    sd_ready = true;
    Serial.println("[SD] Carte prete, logs actives.");
    return true;
#else
    return false;
#endif
}

void sd_log_event(SafetyState state, bool fire, bool smoke, bool phone,
                   bool helmet_ok, bool vest_ok) {
    if (!sd_ready) return;

    File f = SD_MMC.open(LOG_PATH, FILE_APPEND);
    if (!f) {
        Serial.println("[SD] Echec ouverture log (carte retiree ?)");
        sd_ready = false;
        return;
    }
    f.printf("%lu,%d,%d,%d,%d,%d,%d,%d\n",
             (unsigned long)millis(), NODE_ID, (int)state,
             (int)fire, (int)smoke, (int)phone, (int)helmet_ok, (int)vest_ok);
    f.close();
}

#else // ENABLE_SD_LOGGING == 0

bool sd_log_init() { return false; }
void sd_log_event(SafetyState, bool, bool, bool, bool, bool) {}

#endif

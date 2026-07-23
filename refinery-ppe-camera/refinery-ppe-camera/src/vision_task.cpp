#include "vision_task.h"
#include "esp_camera.h"
#include "camera_pins.h"
#include "fire_smoke.h"
#include "safety_event.h"

// --- À adapter après export Edge Impulse ---
#include <refinery-ppe-camera_inferencing.h>

#define EI_CAMERA_RAW_FRAME_BUFFER_COLS   EI_CLASSIFIER_INPUT_WIDTH
#define EI_CAMERA_RAW_FRAME_BUFFER_ROWS   EI_CLASSIFIER_INPUT_HEIGHT

static QueueHandle_t out_queue = nullptr;
static uint8_t *snapshot_buf = nullptr;

static bool ei_camera_init() {
    camera_config_t config;
    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer   = LEDC_TIMER_0;
    config.pin_d0 = Y2_GPIO_NUM;
    config.pin_d1 = Y3_GPIO_NUM;
    config.pin_d2 = Y4_GPIO_NUM;
    config.pin_d3 = Y5_GPIO_NUM;
    config.pin_d4 = Y6_GPIO_NUM;
    config.pin_d5 = Y7_GPIO_NUM;
    config.pin_d6 = Y8_GPIO_NUM;
    config.pin_d7 = Y9_GPIO_NUM;
    config.pin_xclk = XCLK_GPIO_NUM;
    config.pin_pclk = PCLK_GPIO_NUM;
    config.pin_vsync = VSYNC_GPIO_NUM;
    config.pin_href = HREF_GPIO_NUM;
    config.pin_sscb_sda = SIOD_GPIO_NUM;
    config.pin_sscb_scl = SIOC_GPIO_NUM;
    config.pin_pwdn = PWDN_GPIO_NUM;
    config.pin_reset = RESET_GPIO_NUM;
    config.xclk_freq_hz = 20000000;
    config.pixel_format = PIXFORMAT_JPEG;

    if (psramFound()) {
        config.frame_size = FRAMESIZE_QVGA;
        config.jpeg_quality = 12;
        config.fb_count = 2;
    } else {
        config.frame_size = FRAMESIZE_QQVGA;
        config.jpeg_quality = 15;
        config.fb_count = 1;
    }

    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        Serial.printf("[VISION] Erreur init camera 0x%x\n", err);
        return false;
    }
    return true;
}

static bool ei_camera_capture(uint8_t *out_buf) {
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) return false;
    bool converted = fmt2rgb888(fb->buf, fb->len, PIXFORMAT_JPEG, out_buf);
    esp_camera_fb_return(fb);
    // NOTE: si la résolution capturée diffère de la résolution modèle,
    // appliquer ici un resize (utilitaire Edge Impulse image resize).
    return converted;
}

static int ei_camera_get_data(size_t offset, size_t length, float *out_ptr) {
    size_t pixel_ix = offset * 3;
    for (size_t i = 0; i < length; i++) {
        out_ptr[i] = (snapshot_buf[pixel_ix + 2] << 16) +
                     (snapshot_buf[pixel_ix + 1] << 8) +
                     snapshot_buf[pixel_ix];
        pixel_ix += 3;
    }
    return 0;
}

// Boucle de la tâche vision — tourne en continu sur le cœur 1.
static void vision_task_fn(void *pvParameters) {
    bool camera_ok = ei_camera_init();
    fire_smoke_init();

    if (camera_ok) {
        snapshot_buf = (uint8_t *)malloc(EI_CAMERA_RAW_FRAME_BUFFER_COLS *
                                          EI_CAMERA_RAW_FRAME_BUFFER_ROWS * 3);
    }

    if (!camera_ok || !snapshot_buf) {
        Serial.println("[VISION] Camera/buffer indisponible - tache arretee.");
        vTaskDelete(nullptr);
        return;
    }

    Serial.println("[VISION] Tache demarree sur le coeur " + String(xPortGetCoreID()));

    for (;;) {
        if (!ei_camera_capture(snapshot_buf)) {
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }

        ei::signal_t signal;
        signal.total_length = EI_CAMERA_RAW_FRAME_BUFFER_COLS * EI_CAMERA_RAW_FRAME_BUFFER_ROWS;
        signal.get_data = &ei_camera_get_data;

        ei_impulse_result_t result = {0};
        EI_IMPULSE_ERROR err = run_classifier(&signal, &result, false);

        SafetyEvent evt = {};
        evt.frame_ms = millis();

        if (err == EI_IMPULSE_OK) {
#if EI_CLASSIFIER_OBJECT_DETECTION == 1
            for (size_t i = 0; i < result.bounding_boxes_count; i++) {
                auto bb = result.bounding_boxes[i];
                if (bb.value == 0) continue;
                evt.person_present = true;
                String label = String(bb.label);
                if (label == "casque"    && bb.value >= 0.6f) evt.helmet_ok = true;
                if (label == "gilet"     && bb.value >= 0.6f) evt.vest_ok = true;
                if (label == "telephone" && bb.value >= 0.6f) evt.phone_detected = true;
            }
#endif
        } else {
            Serial.printf("[VISION] Erreur inference (%d)\n", err);
        }

        FireSmokeResult fs = fire_smoke_analyze(snapshot_buf,
                                                 EI_CAMERA_RAW_FRAME_BUFFER_COLS,
                                                 EI_CAMERA_RAW_FRAME_BUFFER_ROWS);
        evt.fire_detected = fs.fire;
        evt.smoke_detected = fs.smoke;

        // File de longueur 1 en mode "overwrite" : safety_task lit toujours
        // la dernière frame connue, sans jamais bloquer vision_task.
        xQueueOverwrite(out_queue, &evt);

        // Laisse la main au scheduler (évite de monopoliser le cœur 1 en cas
        // d'inférence très rapide) ; la cadence réelle est de toute façon
        // dominée par le temps de capture+inférence.
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

QueueHandle_t vision_task_start() {
    out_queue = xQueueCreate(1, sizeof(SafetyEvent));
    if (out_queue == nullptr) {
        Serial.println("[VISION] Echec creation file de sortie");
        return nullptr;
    }

    // Cœur 1 (APP_CPU) : charge lourde caméra + inférence, isolée du cœur 0
    // qui gère l'alerte, la SD et le mesh en temps quasi-réel.
    xTaskCreatePinnedToCore(
        vision_task_fn,
        "vision_task",
        16384,      // pile large : buffers image + TFLite Micro
        nullptr,
        2,          // priorité plus haute : la détection ne doit pas être en retard
        nullptr,
        1           // cœur 1 (APP_CPU)
    );

    return out_queue;
}

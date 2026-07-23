#include "fire_smoke.h"

// --- Seuils feu (couleur flamme rouge/orange dominante) ---
static const int   FIRE_R_MIN        = 180;
static const float FIRE_R_OVER_G     = 1.15f;
static const float FIRE_G_OVER_B     = 1.05f;
static const int   FIRE_B_MAX        = 110;
static const float FIRE_PIXEL_RATIO_THRESHOLD = 0.035f; // 3.5% de la frame

// --- Seuils fumée (voile gris : luminance moyenne, saturation basse, faible contraste) ---
static const float SMOKE_LUMA_MIN         = 80.0f;
static const float SMOKE_LUMA_MAX         = 210.0f;
static const float SMOKE_SAT_DROP_RATIO   = 0.55f;  // saturation < 55% de la ligne de base
static const float SMOKE_CONTRAST_DROP_RATIO = 0.65f; // variance < 65% de la ligne de base
static const int   CALIBRATION_FRAMES     = 30;

static bool  baseline_ready = false;
static int   calibration_count = 0;
static float baseline_sat = 0.0f;
static float baseline_var = 0.0f;

void fire_smoke_init() {
    baseline_ready = false;
    calibration_count = 0;
    baseline_sat = 0.0f;
    baseline_var = 0.0f;
}

FireSmokeResult fire_smoke_analyze(const uint8_t *rgb888, uint32_t width, uint32_t height) {
    FireSmokeResult res;
    uint32_t total_pixels = width * height;
    if (total_pixels == 0) return res;

    uint32_t fire_pixel_count = 0;
    float sum_luma = 0.0f;
    float sum_sat = 0.0f;

    // Premier passage : ratio feu + moyennes luminance/saturation
    for (uint32_t i = 0; i < total_pixels; i++) {
        uint8_t r = rgb888[i * 3 + 0];
        uint8_t g = rgb888[i * 3 + 1];
        uint8_t b = rgb888[i * 3 + 2];

        if (r >= FIRE_R_MIN && r > g * FIRE_R_OVER_G && g > b * FIRE_G_OVER_B && b <= FIRE_B_MAX) {
            fire_pixel_count++;
        }

        float luma = 0.299f * r + 0.587f * g + 0.114f * b;
        uint8_t maxc = max(r, max(g, b));
        uint8_t minc = min(r, min(g, b));
        float sat = (maxc == 0) ? 0.0f : (float)(maxc - minc) / (float)maxc;

        sum_luma += luma;
        sum_sat += sat;
    }

    float avg_luma = sum_luma / total_pixels;
    float avg_sat = sum_sat / total_pixels;

    // Second passage : variance de la luminance (mesure de contraste)
    float sum_sq_diff = 0.0f;
    for (uint32_t i = 0; i < total_pixels; i++) {
        uint8_t r = rgb888[i * 3 + 0];
        uint8_t g = rgb888[i * 3 + 1];
        uint8_t b = rgb888[i * 3 + 2];
        float luma = 0.299f * r + 0.587f * g + 0.114f * b;
        float diff = luma - avg_luma;
        sum_sq_diff += diff * diff;
    }
    float variance = sum_sq_diff / total_pixels;

    float fire_ratio = (float)fire_pixel_count / (float)total_pixels;
    res.fire = fire_ratio >= FIRE_PIXEL_RATIO_THRESHOLD;

    // Calibration de la ligne de base sur les premières frames "normales"
    if (!baseline_ready) {
        baseline_sat += avg_sat;
        baseline_var += variance;
        calibration_count++;
        if (calibration_count >= CALIBRATION_FRAMES) {
            baseline_sat /= calibration_count;
            baseline_var /= calibration_count;
            baseline_ready = true;
        }
        return res; // pas de détection fumée pendant la calibration
    }

    bool in_smoke_luma_band = (avg_luma >= SMOKE_LUMA_MIN && avg_luma <= SMOKE_LUMA_MAX);
    bool sat_dropped = avg_sat <= baseline_sat * SMOKE_SAT_DROP_RATIO;
    bool contrast_dropped = variance <= baseline_var * SMOKE_CONTRAST_DROP_RATIO;

    res.smoke = in_smoke_luma_band && sat_dropped && contrast_dropped;

    // Dérive lente de la ligne de base uniquement sur scène jugée normale,
    // pour s'adapter aux variations d'éclairage sans "oublier" une vraie fumée.
    if (!res.fire && !res.smoke) {
        const float alpha = 0.02f;
        baseline_sat = baseline_sat * (1.0f - alpha) + avg_sat * alpha;
        baseline_var = baseline_var * (1.0f - alpha) + variance * alpha;
    }

    return res;
}

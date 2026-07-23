#pragma once
#include <Arduino.h>

/*
 * Détection fumée/feu — heuristique couleur/contraste sur le buffer RGB888
 * déjà utilisé pour l'inférence FOMO (pas de coût de capture supplémentaire).
 *
 * Choix V3 : heuristique plutôt qu'un modèle FOMO dédié, car les jeux de
 * données fumée/feu annotés sont plus rares/coûteux à constituer que EPI.
 * Cette approche est un COMPLÉMENT, pas un remplacement, d'un vrai capteur
 * flamme/gaz en environnement raffinerie réel — voir limites dans le README.
 *
 * - Feu : ratio de pixels "couleur flamme" (rouge/orange dominant) au-dessus
 *   d'un seuil.
 * - Fumée : baisse de saturation + baisse de contraste par rapport à une
 *   ligne de base calibrée en continu sur la scène "normale", dans une bande
 *   de luminance ni trop sombre ni trop claire (voile grisâtre typique).
 */

struct FireSmokeResult {
    bool fire = false;
    bool smoke = false;
};

// Réinitialise la calibration de ligne de base (à appeler au boot)
void fire_smoke_init();

// Analyse une frame RGB888 (width*height*3 octets) et met à jour la ligne de
// base si la scène est jugée "normale" (ni feu ni fumée détecté sur la frame).
FireSmokeResult fire_smoke_analyze(const uint8_t *rgb888, uint32_t width, uint32_t height);

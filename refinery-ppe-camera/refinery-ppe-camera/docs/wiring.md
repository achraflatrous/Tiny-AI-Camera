# Câblage — LED / buzzer / carte SD

L'ESP32-CAM (AI-Thinker) monopolise la plupart de ses GPIO pour la caméra. À partir de la V4, deux configurations sont possibles selon `ENABLE_SD_LOGGING` dans `src/config.h`, car la carte SD (SD_MMC, mode 1 bit) utilise GPIO 2, 4, 12, 13, 14, 15 — ce qui chevauche les broches LED/buzzer utilisées en V1-V3.

## Configuration A — `ENABLE_SD_LOGGING = 0` (pas de carte SD)

| Composant | GPIO | Notes |
|---|---|---|
| LED verte (OK) | GPIO 12 | via résistance 220Ω vers GND |
| LED rouge (Alerte) | GPIO 13 | via résistance 220Ω vers GND |
| Buzzer actif | GPIO 14 | alimenté directement (buzzer actif = pas besoin de PWM) |

## Configuration B — `ENABLE_SD_LOGGING = 1` (carte SD active)

| Composant | GPIO | Notes |
|---|---|---|
| Carte microSD | 2, 4, 12, 13, 14, 15 | bus SD_MMC 1 bit, câblé sur le slot microSD du module |
| LED status (unique) | GPIO 33 | LED rouge embarquée sur la plupart des cartes AI-Thinker, active à l'état bas — aucun câblage externe requis |
| Buzzer | — indisponible | plus de GPIO libre en 1-bit SD ; ajouter un expandeur I2C (ex. PCF8574) si un signal sonore reste nécessaire en plus des logs |

Les états d'alerte restent tous distinguables en Configuration B via des motifs de clignotement différents sur la LED unique (voir `src/alert.cpp`), mais **il n'y a plus d'alarme sonore** — à évaluer selon le niveau de risque acceptable du site.

## Points d'attention

- **GPIO 12 et GPIO 13** sont des broches de "strapping" au boot : évite tout pull-up externe fort dessus. Le montage LED+résistance vers GND (Configuration A) reste sûr.
- Le brochage SD_MMC exact (et la présence réelle de la LED GPIO33) **varie selon les clones** de carte AI-Thinker : vérifier au multimètre / à la documentation du fournisseur avant de souder quoi que ce soit.
- **Alimentation** : brancher les composants externes sur la broche 5V du module, jamais directement sur 3.3V si le composant demande plus de courant que ce que peut fournir un GPIO.
- **Flash** : ne connecter le FTDI (GPIO 0 à GND pour le mode flash) que pendant la programmation, puis débrancher avant l'utilisation autonome.

## Alimentation finale

Alimenter le module par une source 5V stable et continue (adaptateur secteur ou batterie régulée). Éviter l'alimentation par le seul port USB du FTDI pour un fonctionnement en continu — l'appel de courant du Wi-Fi/caméra/SD peut provoquer des redémarrages intempestifs.

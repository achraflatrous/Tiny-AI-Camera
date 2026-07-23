# Tiny AI Camera — Raffinerie

Mini caméra IA embarquée sur **ESP32-CAM**, pour la reconnaissance locale de risques sécurité en environnement raffinerie — **100 % offline, aucune connexion Internet requise à l'exécution**.

## Détections (roadmap)

| Version | Détection ajoutée | Statut |
|---|---|---|
| V1 | Casque + Gilet (EPI) | ✅ |
| V2 | Téléphone portable (zone interdite) | ✅ |
| V3 | Fumée / Feu (heuristique couleur/contraste) | ✅ |
| V4 | Architecture temps réel 2 cœurs + logs SD + mesh ESP-NOW | ✅ ce dépôt |

## Pourquoi ça marche sans Internet

Le modèle d'IA (détection d'objets **FOMO** — *Faster Objects, More Objects*, via [Edge Impulse](https://edgeimpulse.com)) est **entraîné une seule fois dans le cloud Edge Impulse**, puis **exporté en bibliothèque C++ Arduino** et flashé sur l'ESP32-CAM. Une fois flashé, le microcontrôleur tourne **100 % en local** : capture image → inférence → alerte. Aucune requête réseau au runtime — y compris le mesh multi-caméras (V4), qui utilise ESP-NOW en liaison radio directe, sans point d'accès Wi-Fi ni cloud.

## Architecture temps réel (V4) — 2 tâches FreeRTOS, 1 par cœur

L'ESP32 est un dual-core. À partir de la V4, le firmware n'est plus une seule boucle `loop()` mais deux tâches FreeRTOS indépendantes, chacune épinglée sur son propre cœur (`xTaskCreatePinnedToCore`) :

| Tâche | Cœur | Rôle | Priorité |
|---|---|---|---|
| `vision_task` | 1 (APP_CPU) | Capture caméra, inférence FOMO, heuristique fumée/feu | 2 (haute) |
| `safety_task` | 0 (PRO_CPU) | Hystérésis anti faux-positif, alerte LED/buzzer, logs SD, broadcast/écoute mesh ESP-NOW | 1 (normale) |

Les deux tâches communiquent par une **file FreeRTOS d'une frame** (`xQueueOverwrite`) : `safety_task` lit toujours le dernier résultat connu, sans jamais ralentir `vision_task` ni accumuler de retard. Ainsi, une inférence plus lente sur une frame (ex. scène complexe) ne fait pas prendre de retard à l'alerte, et l'alerte/logs/mesh ne volent jamais de temps de calcul à la détection.

Le choix « feu = priorité maximale » se traduit aussi au niveau temps réel : `alert_state_confirm_frames()` exige seulement 2 frames de confirmation pour le feu contre 3 pour les autres états, donc un temps de réaction plus court.

## Matériel

- ESP32-CAM (module AI-Thinker, OV2640)
- Programmateur FTDI (USB-TTL) pour le flash
- LED (+ buzzer si `ENABLE_SD_LOGGING=0`) pour l'alerte locale — voir [`docs/wiring.md`](docs/wiring.md)
- Carte microSD (si `ENABLE_SD_LOGGING=1`)
- Alimentation 5V stable (le Wi-Fi radio de l'ESP32 pique du courant au démarrage caméra/SD)

## Structure du dépôt

```
refinery-ppe-camera/
├── platformio.ini          # config PlatformIO (build ESP32-CAM)
├── src/
│   ├── main.cpp             # setup() : crée les 2 tâches puis se libère (vTaskDelete)
│   ├── config.h              # NODE_ID, activation SD/mesh, brochage
│   ├── camera_pins.h        # brochage caméra AI-Thinker
│   ├── safety_event.h       # struct SafetyEvent échangée entre les 2 cœurs
│   ├── vision_task.h/.cpp   # cœur 1 : capture + inférence + fumée/feu
│   ├── safety_task.h/.cpp   # cœur 0 : hystérésis + alerte + SD + mesh
│   ├── alert.h/.cpp         # gestion LED/buzzer (2 modes selon ENABLE_SD_LOGGING)
│   ├── fire_smoke.h/.cpp    # heuristique détection fumée/feu (couleur + contraste)
│   ├── sd_log.h/.cpp        # logs CSV horodatés sur carte SD
│   └── mesh.h/.cpp          # broadcast/écoute ESP-NOW multi-caméras
├── model/
│   └── README.md            # comment entraîner et exporter le modèle FOMO
└── docs/
    └── wiring.md             # schéma de câblage (2 configurations selon ENABLE_SD_LOGGING)
```

## Démarrage rapide

1. **Entraîner le modèle** (une seule fois, avec Internet) : voir [`model/README.md`](model/README.md).
2. **Exporter** le modèle Edge Impulse en bibliothèque Arduino (.zip), l'ajouter dans PlatformIO (`lib/`).
3. **Configurer** `src/config.h` : `NODE_ID` (unique par caméra), `ENABLE_SD_LOGGING`, `ENABLE_MESH`.
4. **Câbler** selon la configuration choisie : voir [`docs/wiring.md`](docs/wiring.md).
5. **Flasher** :
   ```bash
   pio run -t upload
   pio device monitor
   ```
6. Débrancher le FTDI, alimenter en 5V autonome. Les deux tâches tournent seules, sans réseau.

## Logique d'alerte (V1 + V2 + V3)

Ordre de priorité, du plus critique au moins critique :

1. **Feu** détecté → alerte maximale (pulsations rapides, 120ms)
2. **Fumée** détectée → alerte (pulsations lentes, 700ms)
3. **Téléphone** détecté en zone interdite → alerte (pulsations moyennes, 300ms)
4. **EPI incomplet** (casque ou gilet manquant, personne détectée) → alerte continue
5. **EPI complet** → OK (LED verte)
6. **Personne non détectée** → veille (LED éteinte)

Chaque bascule vers un état d'alerte est confirmée sur plusieurs frames consécutives avant application (2 frames pour le feu, 3 pour les autres) ; le retour à OK/veille est immédiat.

## ⚠️ Limites de la détection fumée/feu (V3)

La détection fumée/feu de cette V1-V3 est une **heuristique couleur/contraste embarquée**, pas un modèle entraîné : elle repère les pixels de teinte flamme (rouge/orange) pour le feu, et une perte de saturation/contraste par rapport à une scène de référence pour la fumée. C'est un complément utile et gratuit en calcul, mais :

- elle peut être perturbée par un éclairage changeant, des reflets orangés (soleil couchant, éclairage sodium), de la buée sur l'objectif ;
- elle **ne remplace pas un détecteur de fumée/flamme certifié** en environnement raffinerie réel ;
- pour fiabiliser, prévoir à terme un modèle FOMO dédié entraîné sur images fumée/feu réelles du site (voir `model/README.md`), et/ou coupler à un capteur physique (détecteur de flamme IR, capteur de fumée) en amont de toute action automatisée.

## Logs SD (V4)

Si `ENABLE_SD_LOGGING=1`, chaque changement d'état confirmé est ajouté en CSV (`/refinery_log.csv` sur la carte) : horodatage `millis()` (pas d'heure murale — aucune synchronisation réseau possible en offline), identifiant du nœud, état, et détail des détections. La carte SD étant optionnelle et son absence non bloquante (le firmware continue de fonctionner sans logs si l'init échoue).

## Mesh multi-caméras ESP-NOW (V4)

Si `ENABLE_MESH=1`, chaque nœud diffuse en broadcast ESP-NOW son état dès qu'il bascule vers un état critique (feu/fumée/téléphone/EPI), et écoute simultanément les broadcasts des caméras voisines. Objectif : qu'une caméra qui ne voit pas encore un départ de feu soit tout de même alertée par une caméra voisine qui le voit. Aucun point d'accès Wi-Fi requis — liaison radio directe, offline. Portée à valider sur site (structures métalliques d'une raffinerie = fort atténuateur).

## Licence

MIT — voir [LICENSE](LICENSE).

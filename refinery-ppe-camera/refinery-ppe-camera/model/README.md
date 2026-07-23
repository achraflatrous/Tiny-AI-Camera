# Entraînement du modèle (Edge Impulse FOMO)

Cette étape se fait **une seule fois, avec Internet**, sur [studio.edgeimpulse.com](https://studio.edgeimpulse.com). Le résultat est ensuite exporté et embarqué : à partir de là, l'ESP32-CAM n'a plus besoin de réseau.

## 1. Créer le projet

- Type de projet : **Images** → **Object Detection**
- Cible : ESP32 (Espressif ESP-EYE / ESP32-CAM)

## 2. Collecter les données

- Photos prises directement avec l'ESP32-CAM (endpoint `/capture` en mode debug Wi-Fi temporaire, ou appareil photo classique) dans les conditions réelles de la raffinerie (éclairage, distance, angle de la caméra fixe).
- Minimum recommandé : 150–200 images par classe (`casque`, `gilet`), avec variations (présent / absent / partiel / différentes personnes).
- Étiquetage : bounding box autour du casque et du gilet sur chaque image (outil d'annotation intégré à Edge Impulse).

## 3. Impulse Design

- Image data → **Image (96x96, grayscale ou RGB selon budget RAM)**
- Learning block : **Object Detection (FOMO)** — modèle très léger, conçu pour microcontrôleurs
- Labels : `casque`, `gilet`, `telephone`

> **V2** : le label `telephone` doit couvrir le téléphone tenu en main sous plusieurs angles (à l'oreille, devant soi, dans une poche visible). Comme il est souvent petit à l'image, veiller à annoter des bounding boxes serrées et à varier les distances de prise de vue pour que FOMO (grille de détection basse résolution) le capte correctement.

## 4. Entraîner et valider

- Lancer l'entraînement dans le Studio.
- Vérifier F1-score par classe et tester sur le flux caméra live (fonction "Live classification" avec le téléphone ou l'ESP32-CAM connecté temporairement).

## 5. Exporter en bibliothèque Arduino

- Onglet **Deployment** → **Arduino library** → Build
- Télécharger le `.zip` généré (ex. `ei-refinery-ppe-camera-arduino-1.0.0.zip`)
- Dans PlatformIO : décompresser dans `lib/` à la racine du projet
- Adapter l'include dans `src/main.cpp` (`#include <refinery-ppe-camera_inferencing.h>`) si le nom généré diffère

## 6. Après export : plus aucune dépendance réseau

Le firmware compilé contient les poids du modèle directement dans le binaire flashé. L'ESP32-CAM peut ensuite fonctionner **isolé du réseau** en continu.

## Ré-entraînement futur (V3)

Pour ajouter les classes `fumee`, `feu`, reprendre les étapes 2 à 5 en ajoutant les nouvelles classes et ré-exporter la bibliothèque.

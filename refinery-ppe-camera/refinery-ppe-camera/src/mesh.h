#pragma once
#include <Arduino.h>
#include "alert.h"

/*
 * ESP-NOW : liaison radio directe caméra-à-caméra, sans point d'accès Wi-Fi
 * ni Internet. Chaque nœud diffuse son état critique en broadcast ; les
 * autres nœuds à portée le reçoivent et peuvent l'agréger (ex : une caméra
 * qui détecte un début de fumée informe les caméras voisines même si
 * elles-mêmes ne voient pas encore le foyer).
 *
 * Portée typique : quelques dizaines de mètres en extérieur dégagé, bien
 * moins en environnement industriel dense (structures métalliques) — à
 * valider sur site, éventuellement avec des répéteurs ESP-NOW dédiés.
 */

struct MeshMessage {
    uint8_t node_id;
    uint8_t state;        // valeur numérique de SafetyState
    uint32_t uptime_ms;   // horodatage local de l'émetteur (pas d'heure murale)
};

bool mesh_init();

// Diffuse l'état local à tous les nœuds à portée (broadcast, non bloquant).
void mesh_broadcast(SafetyState state);

// Récupère le prochain message reçu d'un nœud voisin, s'il y en a un en
// attente. Retourne false si la file de réception est vide.
bool mesh_receive(MeshMessage *out);

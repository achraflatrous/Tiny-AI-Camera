#pragma once
#include <Arduino.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

// Crée la file de sortie (une frame analysée = un SafetyEvent) et lance la
// tâche de vision épinglée sur le cœur 1 (APP_CPU). Retourne la file créée,
// à passer à safety_task pour la lecture.
QueueHandle_t vision_task_start();

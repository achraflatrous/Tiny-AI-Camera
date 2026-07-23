#pragma once
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

// Lance la tâche sécurité (hystérésis + alerte + logs SD + mesh) épinglée
// sur le cœur 0 (PRO_CPU), consommant les événements produits par vision_task.
void safety_task_start(QueueHandle_t vision_queue);

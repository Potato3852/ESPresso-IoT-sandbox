#pragma once
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "MqttClient.hpp"

namespace tasks {

struct MqttTaskParams {
    QueueHandle_t data_queue;
    QueueHandle_t alarm_queue;
    network::MqttClient* mqtt_client;
};

void mqtt_task_entry(void* pvParameters);

} // namespace tasks
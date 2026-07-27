#pragma once 
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "NtcThermistor.hpp"

namespace tasks {

struct SensorTaskParams {
    QueueHandle_t data_queue;
    sensors::NtcThermistor* thermistor;
};

void sensor_task_entry(void* pvParametres);

} // namespace tasks
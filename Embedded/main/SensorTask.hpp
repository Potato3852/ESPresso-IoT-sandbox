#pragma once 
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

namespace sensors {
    class NtcThermistor;
    class Photoresistor;
}

namespace tasks {

struct SensorTaskParams {
    QueueHandle_t data_queue;
    sensors::NtcThermistor* thermistor;
    sensors::Photoresistor* photo_sensor;
};

void sensor_task_entry(void* pvParametres);

} // namespace tasks
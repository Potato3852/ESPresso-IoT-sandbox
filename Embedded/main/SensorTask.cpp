#include "SensorTask.hpp"
#include "SharedMessages.hpp"
#include "esp_log.h"
#include "freertos/task.h"

static const char* TAG = "SENSOR_TASK";

namespace tasks {

void sensor_task_entry(void* pvParameters) {
    auto* params = static_cast<SensorTaskParams*>(pvParameters);

    while (true) {
        if (auto temp = params->thermistor->readTemperatureCelsius(); temp.has_value()) {
            messages::UnifiedPacket packet = {};
            packet.type = messages::PacketType::TEMPERATURE;
            packet.payload.sensor.value = temp.value();
            packet.payload.sensor.timestamp = xTaskGetTickCount();

            if (xQueueSend(params->data_queue, &packet, pdMS_TO_TICKS(100)) != pdPASS) {
                ESP_LOGW(TAG, "Queue is full, packet dropped!");
            }
        } else {
            ESP_LOGE(TAG, "Failed to read thermistor!");
        }

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
};

} // namespace tasks
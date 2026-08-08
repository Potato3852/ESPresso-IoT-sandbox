#include "SensorTask.hpp"
#include "SharedMessages.hpp"
#include "PhotoSensor.hpp"
#include "NtcThermistor.hpp"
#include "esp_log.h"
#include "freertos/task.h"

static const char* TAG = "SENSOR_TASK";

namespace tasks {

void sensor_task_entry(void* pvParameters) {
    auto* params = static_cast<SensorTaskParams*>(pvParameters);

    if (!params || !params->thermistor || !params->photo_sensor) {
        ESP_LOGE(TAG, "Invalid task parameters pointer!");
        vTaskDelete(nullptr);
        return;
    }

    // Fallback constants
    constexpr float TEMP_ERROR_FALLBACK  = -999.0f;
    constexpr float LIGHT_ERROR_FALLBACK = -1.0f;

    while (true) {
        const auto temp_opt  = params->thermistor->readTemperatureCelsius();
        const auto light_opt = params->photo_sensor->readLightPercentage();

        // Check values
        const float temp_val  = temp_opt.value_or(TEMP_ERROR_FALLBACK);
        const float light_val = light_opt.value_or(LIGHT_ERROR_FALLBACK);

        ESP_LOGI(TAG, "Telemetry read -> Temp: %.2f °C | Light: %.1f %%", temp_val, light_val);

        if (temp_opt.has_value() && light_opt.has_value()) {
            messages::UnifiedPacket packet = {};
            packet.type = messages::PacketType::TEMPERATURE;
            
            packet.payload.sensor.temperature_c = temp_opt.value();
            packet.payload.sensor.light_percent = light_opt.value();
            packet.payload.sensor.timestamp_ms = pdTICKS_TO_MS(xTaskGetTickCount());

            if (xQueueSend(params->data_queue, &packet, pdMS_TO_TICKS(100)) != pdPASS) {
                ESP_LOGW(TAG, "Queue is full, packet dropped!");
            }
        } else {
            ESP_LOGE(TAG, "Sensor read failure! [Temp OK: %d, Light OK: %d]", 
                     temp_opt.has_value(), light_opt.has_value());
        }

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
};

} // namespace tasks
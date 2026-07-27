#include "MqttTask.hpp"
#include "SharedMessages.hpp"
#include "esp_log.h"
#include "freertos/task.h"

static const char* TAG = "MQTT_TASK";

namespace tasks {

void mqtt_task_entry(void* pvParameters) {
    auto* params = static_cast<MqttTaskParams*>(pvParameters);
    messages::UnifiedPacket packet;

    while (true) {
        if (xQueueReceive(params->data_queue, &packet, portMAX_DELAY) == pdTRUE) {
            switch (packet.type) {
                case messages::PacketType::TEMPERATURE:
                    params->mqtt_client->publish(
                        "sensor/room/raw", 
                        &packet.payload.sensor, 
                        sizeof(messages::SensorData), 
                        0
                    );
                    break;
                    
                case messages::PacketType::ALARM:
                    params->mqtt_client->publish(
                        "sensor/room/alarms", 
                        &packet.payload.alarm, 
                        sizeof(messages::AlarmData), 
                        0
                    );
                    break;
            }
        }
    }
}

} // namespace tasks
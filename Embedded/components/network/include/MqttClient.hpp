#pragma once

#include "mqtt_client.h"
#include <string>

namespace network {

struct MqttConfig {
    std::string broker_uri;
    std::string client_id = "esp32_origin";
    std::string username  = "";
    std::string password  = "";
};

class MqttClient {
private:
    MqttConfig m_config;
    esp_mqtt_client_handle_t m_client = nullptr;
    bool m_is_connected = false;

    static void mqtt_event_handler(void *handler_ards, esp_event_base_t base, int32_t event_id, void *event_data);
public:
    explicit MqttClient(const MqttConfig& config);
    ~MqttClient();

    MqttClient(const MqttClient&) = delete;
    MqttClient& operator=(const MqttClient&) = delete;
    
    bool init();

    int publish(const std::string& topic, const void* payload, size_t len, int qos = 0, int retain = 0);
};
} // namespace network
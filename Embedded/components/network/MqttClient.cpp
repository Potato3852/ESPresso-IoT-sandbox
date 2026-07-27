#include "MqttClient.hpp"
#include "esp_log.h"

static const char *TAG = "MQTT_CLIENT";

namespace network {

MqttClient::MqttClient(const MqttConfig& config) : m_config(config) {}

MqttClient::~MqttClient() {
    if (m_client) {
        esp_mqtt_client_destroy(m_client);
    }
}

void MqttClient::mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data) {
    esp_mqtt_event_handle_t event = static_cast<esp_mqtt_event_handle_t>(event_data);
    MqttClient* client_instance = static_cast<MqttClient*>(handler_args);

    switch ((esp_mqtt_event_id_t)event_id) {
        case MQTT_EVENT_CONNECTED:
            ESP_LOGI(TAG, "MQTT_EVENT_CONNECTED to broker");
            client_instance->m_is_connected = true;
            break;
        case MQTT_EVENT_DISCONNECTED:
            ESP_LOGI(TAG, "MQTT_EVENT_DISCONNECTED");
            client_instance->m_is_connected = false;
            break;
        case MQTT_EVENT_PUBLISHED:
            ESP_LOGD(TAG, "MQTT_EVENT_PUBLISHED, msg_id=%d", event->msg_id);
            break;
        case MQTT_EVENT_ERROR:
            ESP_LOGE(TAG, "MQTT_EVENT_ERROR");
            break;
        default:
            break;
    }
}

bool MqttClient::init() {
    esp_mqtt_client_config_t mqtt_cfg = {};
    mqtt_cfg.broker.address.uri = m_config.broker_uri.c_str();
    
    // Заполняем только если есть логин/пароль
    if (!m_config.username.empty()) {
        mqtt_cfg.credentials.username = m_config.username.c_str();
        mqtt_cfg.credentials.authentication.password = m_config.password.c_str();
    }
    
    mqtt_cfg.credentials.client_id = m_config.client_id.c_str();

    ESP_LOGI(TAG, "Initializing MQTT Client, Broker URI: %s", m_config.broker_uri.c_str());

    m_client = esp_mqtt_client_init(&mqtt_cfg);
    if (!m_client) {
        ESP_LOGE(TAG, "Failed to initialize MQTT client");
        return false;
    }

    // Регистрируем обработчик событий, передаем this чтобы иметь доступ к классу
    esp_mqtt_client_register_event(m_client, MQTT_EVENT_ANY, mqtt_event_handler, this);
    
    // Запускаем клиента (он сам будет пытаться переподключаться при обрыве Wi-Fi)
    esp_mqtt_client_start(m_client);
    
    return true;
}

int MqttClient::publish(const std::string& topic, const void* payload, size_t len, int qos, int retain) {
    if (!m_is_connected || !m_client) {
        ESP_LOGW(TAG, "Cannot publish: MQTT client is not connected");
        return -1;
    }

    int msg_id = esp_mqtt_client_publish(m_client, topic.c_str(), static_cast<const char*>(payload), len, qos, retain);
    ESP_LOGI(TAG, "Sent raw publish successful, msg_id=%d, len=%d", msg_id, len);
    return msg_id;
}
} // namespace network
#pragma once

#include "esp_wifi.h"
#include "esp_event.h"

#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1

namespace network {

struct WiFiConfig {
    const char* ssid;
    const char* password;
    uint8_t mac_address[6] = {0x24, 0x0A, 0xC4, 0x12, 0x34, 0x57};
    int8_t max_tx_power = 30;
    uint8_t max_retries = 5;
    bool require_pmf = true;
    wifi_auth_mode_t auth_mode = WIFI_AUTH_WPA2_PSK;
};

class WiFiStation {
private:
    WiFiConfig m_config;
    bool m_is_initialized = false;

    static void event_handler(void* arg, esp_event_base_t event_base, 
        int32_t event_id, void* event_data);

public:
    explicit WiFiStation(const WiFiConfig& config);
    ~WiFiStation() = default;
    
    WiFiStation(const WiFiStation&) = delete;
    WiFiStation& operator=(const WiFiStation&) = delete;

    bool init();
    bool connect(TickType_t timeout_ticks = portMAX_DELAY);
};

} // namespace network
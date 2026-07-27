idf_component_register(
    SRCS "WiFiStation.cpp" "MqttClient.cpp"
    INCLUDE_DIRS "include"
    REQUIRES esp_wifi esp_event nvs_flash mqtt
)
idf_component_register(
    SRCS "NtcThermistor.cpp" "PhotoSensor.cpp"
    INCLUDE_DIRS "include"
    REQUIRES esp_adc common
)
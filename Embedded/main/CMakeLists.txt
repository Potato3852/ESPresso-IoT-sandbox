idf_component_register(
    SRCS 
        "main.cpp"
        "SensorTask.cpp"
        "MqttTask.cpp"
    INCLUDE_DIRS "."
    REQUIRES common sensors network driver freertos gpio_cust
)
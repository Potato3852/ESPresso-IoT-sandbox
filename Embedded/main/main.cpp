#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "esp_adc/adc_oneshot.h"

#include "WiFiStation.hpp"
#include "MqttClient.hpp"
#include "NtcThermistor.hpp"
#include "PhotoSensor.hpp"
#include "SharedMessages.hpp"

#include "SensorTask.hpp"
#include "MqttTask.hpp"
#include "Button.hpp"
#include "gpio_cust.hpp"
#include "Profiler.hpp"

static const char *TAG = "MAIN";

/// Static allocation of task parameters to guarantee stack safety beyond app_main execution
static tasks::SensorTaskParams s_sensor_params;
static tasks::MqttTaskParams s_mqtt_params;
static tasks::ButtonTaskParams s_button_params;

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "System initialization started...");

    // 1. Create central FreeRTOS IPC queue
    QueueHandle_t main_queue = xQueueCreate(10, sizeof(messages::UnifiedPacket));
    if (main_queue == nullptr) {
        ESP_LOGE(TAG, "Failed to allocate FreeRTOS Queue memory!");
        return;
    }

    // --- Benchmark Phase ---
    gpio_set_level(GPIO_NUM_8, 1);
    HardcoreGPIO::Gpio<8>::set_high();

    {
        utils::ScopedProfiler prof("ESP-IDF gpio_set_level");
        gpio_set_level(GPIO_NUM_8, 0);
        gpio_set_level(GPIO_NUM_8, 1);
    }

    {
        utils::ScopedProfiler prof("HardcoreGPIO toggle");
        HardcoreGPIO::Gpio<8>::toggle();
        HardcoreGPIO::Gpio<8>::toggle();
    }
    // -----------------------

    // 2. Wi-Fi Subsystem Configuration & Initialization
    network::WiFiConfig my_wifi_config;
    my_wifi_config.ssid = "S25_Ultra";
    my_wifi_config.password = "260452742138";
    
    static network::WiFiStation wifi(my_wifi_config);
    wifi.init();
    wifi.connect();

    // 3. MQTT Broker Connection Setup
    network::MqttConfig mqtt_cfg;
    mqtt_cfg.broker_uri = "mqtt://10.205.233.170:1883";

    static network::MqttClient mqtt(mqtt_cfg);
    mqtt.init();

    // 4. Hardware Analog Peripheral (ADC1) & Sensor Initialization
    adc_oneshot_unit_handle_t adc1_handle;
    adc_oneshot_unit_init_cfg_t init_config1 = {
        .unit_id = ADC_UNIT_1,
        .clk_src = static_cast<adc_oneshot_clk_src_t>(0),
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config1, &adc1_handle));

    // NTC Thermistor on ADC1 Channel 0
    static sensors::NtcThermistor temp_sensor(adc1_handle, ADC_CHANNEL_0);
    temp_sensor.init();

    // Photoresistor (LDR) on ADC1 Channel 1
    static sensors::Photoresistor photo_sensor(adc1_handle, ADC_CHANNEL_1);
    photo_sensor.init();

    // 5. Populate Task Execution Contexts
    s_sensor_params.data_queue  = main_queue;
    s_sensor_params.thermistor  = &temp_sensor;
    s_sensor_params.photo_sensor = &photo_sensor;

    s_mqtt_params.data_queue   = main_queue;
    s_mqtt_params.mqtt_client  = &mqtt;

    s_button_params.data_queue = main_queue;

    // Interrupt service routine setup
    HardcoreGPIO::Gpio<8>::set_high();
    ESP_ERROR_CHECK(gpio_install_isr_service(0));

    // 6. Spawn Independent FreeRTOS Worker Tasks
    xTaskCreate(tasks::sensor_task_entry, "sensor_task", 3072, &s_sensor_params, 5, nullptr);
    xTaskCreate(tasks::mqtt_task_entry,   "mqtt_task",   3072, &s_mqtt_params,   4, nullptr);
    xTaskCreate(tasks::button_task,       "button_task", 2048, &s_button_params, 10, nullptr);

    ESP_LOGI(TAG, "All worker tasks successfully spawned. Initialization complete.");
}
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "esp_adc/adc_oneshot.h"

#include "WiFiStation.hpp"
#include "MqttClient.hpp"
#include "NtcThermistor.hpp"
#include "SharedMessages.hpp"

#include "SensorTask.hpp"
#include "MqttTask.hpp"
#include "Button.hpp"
#include "gpio_cust.hpp"
#include "Profiler.hpp"

static const char *TAG = "MAIN";

// Выделяем память под параметры тасок (static, чтобы не сгорели на стеке app_main)
static tasks::SensorTaskParams s_sensor_params;
static tasks::MqttTaskParams s_mqtt_params;
static tasks::ButtonTaskParams s_button_params;

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "System starting...");

    // 1. Создаем очередь FreeRTOS на 10 элементов
    QueueHandle_t main_queue = xQueueCreate(10, sizeof(messages::UnifiedPacket));
    if (main_queue == nullptr) {
        ESP_LOGE(TAG, "Failed to create FreeRTOS Queue!");
        return;
    }

    // Banchmark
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
    // ---

    // 2. Инициализация Wi-Fi
    network::WiFiConfig my_wifi_config;
    my_wifi_config.ssid = "S25_Ultra";
    my_wifi_config.password = "260452742138";
    
    // Обязательно передаем указатели/ссылки на синглтоны или статические объекты
    static network::WiFiStation wifi(my_wifi_config);
    wifi.init();
    wifi.connect();

    // 3. Инициализация MQTT
    network::MqttConfig mqtt_cfg;
    mqtt_cfg.broker_uri = "mqtt://10.205.233.170:1883";

    static network::MqttClient mqtt(mqtt_cfg);
    mqtt.init();

    // 4. Инициализация АЦП и Сенсора
    adc_oneshot_unit_handle_t adc1_handle;
    adc_oneshot_unit_init_cfg_t init_config1 = {
        .unit_id = ADC_UNIT_1,
        .clk_src = static_cast<adc_oneshot_clk_src_t>(0),
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config1, &adc1_handle));

    static sensors::NtcThermistor temp_sensor(adc1_handle, ADC_CHANNEL_0);
    temp_sensor.init();

    // 5. Заполняем параметры и запускаем независимые задачи
    s_sensor_params.data_queue = main_queue;
    s_sensor_params.thermistor = &temp_sensor;

    s_mqtt_params.data_queue = main_queue;
    s_mqtt_params.mqtt_client = &mqtt;

    s_button_params.data_queue = main_queue;

    HardcoreGPIO::Gpio<8>::set_high();
    ESP_ERROR_CHECK(gpio_install_isr_service(0));

    // Стек 3072 байт, приоритеты: Сенсор = 5, MQTT = 4
    xTaskCreate(tasks::sensor_task_entry, "sensor_task", 3072, &s_sensor_params, 5, NULL);
    xTaskCreate(tasks::mqtt_task_entry,   "mqtt_task",   3072, &s_mqtt_params,   4, NULL);
    xTaskCreate(tasks::button_task, "button_task", 2048, &s_button_params, 10, NULL);

    ESP_LOGI(TAG, "Tasks launched! Main exiting initialization phase.");
}
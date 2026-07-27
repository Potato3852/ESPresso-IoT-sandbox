#pragma once
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "SharedMessages.hpp"

class Button {
    private:
    gpio_num_t m_pin;
    TaskHandle_t m_task_to_notify;
    
    static void IRAM_ATTR isr_handler(void* arg) {
        Button* btn = static_cast<Button*>(arg);
        
        BaseType_t high_task_woken = pdFALSE;
        
        vTaskNotifyGiveFromISR(btn->m_task_to_notify, &high_task_woken);
        
        if (high_task_woken) {
            portYIELD_FROM_ISR();
        }
    }
    
public:
Button(gpio_num_t pin) : m_pin(pin), m_task_to_notify(nullptr) {}

void begin(TaskHandle_t task_handle) {
    this->m_task_to_notify = task_handle;

    gpio_config_t io_conf = {
            .pin_bit_mask = (1ULL << m_pin),
            .mode = GPIO_MODE_INPUT,
            .pull_up_en = GPIO_PULLUP_ENABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_NEGEDGE,
        };
        
        gpio_config(&io_conf);

        esp_err_t err = gpio_install_isr_service(0);
        if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
            // pupupu
        }

        gpio_isr_handler_add(m_pin, isr_handler, (void*)this); 
    }
};

namespace tasks {

struct ButtonTaskParams {
    QueueHandle_t data_queue;
    Button* btn;
};

void button_task(void* pvParameters) {
    static const char* TAG = "BUTTON_TASK";
    ButtonTaskParams* params = static_cast<ButtonTaskParams*>(pvParameters);
    Button* btn = params->btn;
    
    btn->begin(xTaskGetCurrentTaskHandle());
    
    gpio_reset_pin(GPIO_NUM_5);
    gpio_set_direction(GPIO_NUM_5, GPIO_MODE_OUTPUT);
    gpio_set_level(GPIO_NUM_5, 0);

    while (true) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        ESP_LOGI(TAG, "The button has been pressed, working...");

        messages::UnifiedPacket packet = {};
        packet.type = messages::PacketType::ALARM;
        snprintf(packet.payload.alarm.task_name, sizeof(packet.payload.alarm.task_name), "button_task");
        packet.payload.alarm.reason = messages::AlarmType::TestAlarm;

        if (xQueueSend(params->data_queue, &packet, pdMS_TO_TICKS(200)) != pdTRUE) {
            ESP_LOGW(TAG, "Failed to send test alarm to queue");
        }   

        gpio_set_level(GPIO_NUM_5, 1);
        vTaskDelay(200 / portTICK_PERIOD_MS);
        gpio_set_level(GPIO_NUM_5, 0);
    }
};

} // namespace tasks
#pragma once
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "SharedMessages.hpp"
#include "gpio_cust.hpp"
#include "esp_log.h"

inline TaskHandle_t g_button_task_handle = nullptr;

namespace tasks {

struct ButtonTaskParams {
    QueueHandle_t data_queue;
};

void button_task(void* pvParameters) {
    static const char* TAG = "BUTTON_TASK";
    ButtonTaskParams* params = static_cast<ButtonTaskParams*>(pvParameters);
    g_button_task_handle = xTaskGetCurrentTaskHandle();
    
    // Using custom HAL for work 
    using BtnPin = HardcoreGPIO::Gpio<4>;
    using LedPin = HardcoreGPIO::Gpio<5>;

    BtnPin::init(HardcoreGPIO::Mode::Input, HardcoreGPIO::Pull::Up);
    LedPin::init(HardcoreGPIO::Mode::Output);
    LedPin::set_low();

    constexpr auto isr_callback = []() {
        // fix jitter
        static uint32_t last_isr_time = 0;
        uint32_t current_time = xTaskGetTickCountFromISR();

        if (current_time - last_isr_time > pdMS_TO_TICKS(50)) {
            BaseType_t high_task_woken = pdFALSE;
            if (g_button_task_handle != nullptr) {
                vTaskNotifyGiveFromISR(g_button_task_handle, &high_task_woken);
            }
            if (high_task_woken) {
                portYIELD_FROM_ISR();
            }
            last_isr_time = current_time; // update after success
        }
    };

    BtnPin::attach_interrupt<isr_callback>(HardcoreGPIO::IntrType::FallingEdge);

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
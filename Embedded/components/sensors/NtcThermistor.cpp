#include "NtcThermistor.hpp"
#include <cmath>
#include "esp_log.h"

static const char *TAG = "NTC_DRIVER";

namespace sensors {

NtcThermistor::NtcThermistor(adc_oneshot_unit_handle_t adc_handle, adc_channel_t channel)
    : m_adc_handle(adc_handle), m_channel(channel) {}

bool NtcThermistor::init() {
    adc_oneshot_chan_cfg_t config = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    
    esp_err_t err = adc_oneshot_config_channel(m_adc_handle, m_channel, &config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to config ADC channel: %s", esp_err_to_name(err));
        return false;
    }
    return true;
}

std::optional<float> NtcThermistor::readTemperatureCelsius() {
    int raw_val = 0;
    esp_err_t err = adc_oneshot_read(m_adc_handle, m_channel, &raw_val);

    if (err != ESP_OK) {
        ESP_LOGE("NTC", "ADC read failed");
        return std::nullopt;
    }

    if (raw_val <= 0 || raw_val >= 4095) {
        ESP_LOGW("NTC", "ADC reading out of bounds (Check wiring!)");
        return std::nullopt;
    }

    float resistance = SERIES_RESISTOR / ((4095.0f / static_cast<float>(raw_val)) - 1.0f);

    float steinhart;
    steinhart = resistance / NOMINAL_RESISTANCE;
    steinhart = std::log(steinhart);
    steinhart /= B_COEFFICIENT;
    steinhart += 1.0f / (NOMINAL_TEMPERATURE + 273.15f);
    steinhart = 1.0f / steinhart;
    steinhart -= 273.15f;

    return steinhart;
}

} // namespace sensors
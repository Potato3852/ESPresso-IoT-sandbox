#include "NtcThermistor.hpp"
#include "esp_log.h"
#include "Profiler.hpp"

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
        ESP_LOGE(TAG, "ADC read failed");
        return std::nullopt;
    }

    if (raw_val <= 0 || raw_val >= 4095) {
        ESP_LOGW(TAG, "ADC reading out of bounds (Check wiring!)");
        return std::nullopt;
    }

    return LUT[raw_val];
}

} // namespace sensors
#include "PhotoSensor.hpp"
#include "esp_log.h"
#include <algorithm>

static const char *TAG = "LDR_DRIVER";

namespace sensors {

Photoresistor::Photoresistor(adc_oneshot_unit_handle_t adc_handle, adc_channel_t channel)
    : m_adc_handle(adc_handle), m_channel(channel) {}

bool Photoresistor::init() {
    adc_oneshot_chan_cfg_t config = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    const esp_err_t err = adc_oneshot_config_channel(m_adc_handle, m_channel, &config);
    return err == ESP_OK;
}

std::optional<float> Photoresistor::readLightPercentage() {
    int raw_adc_value = 0;
    const esp_err_t err = adc_oneshot_read(m_adc_handle, m_channel, &raw_adc_value);

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read ADC channel %d: %s", m_channel, esp_err_to_name(err));
        return std::nullopt;
    }

    constexpr int32_t MIN_ADC_VALUE = 0;
    constexpr int32_t MAX_ADC_VALUE = 4095;
    constexpr std::size_t LUT_SIZE = detail::LUT_SIZE;
    constexpr int32_t STEP = MAX_ADC_VALUE / static_cast<int32_t>(LUT_SIZE - 1);

    const int32_t clamped_raw = std::clamp<int32_t>(raw_adc_value, MIN_ADC_VALUE, MAX_ADC_VALUE);

    std::size_t idx = static_cast<std::size_t>(clamped_raw / STEP);
    int32_t rem = clamped_raw % STEP;

    // Edge case handling to prevent out-of-bounds array access on upper bound
    if (idx >= LUT_SIZE - 1) {
        idx = LUT_SIZE - 2;
        rem = STEP;
    }

    const float result = LUT[idx] + (LUT[idx + 1] - LUT[idx]) * (static_cast<float>(rem) / static_cast<float>(STEP));

    return std::clamp(result, 0.0f, 100.0f);
}

} // namespace sensors
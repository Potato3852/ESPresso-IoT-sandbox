#pragma once

#include <cstdint>
#include <optional>
#include "esp_adc/adc_oneshot.h"

namespace sensors {

class NtcThermistor {
public:
    explicit NtcThermistor(adc_oneshot_unit_handle_t adc_handle, adc_channel_t channel);
    bool init();

    [[nodiscard]] std::optional<float> readTemperatureCelsius();

private:
    adc_oneshot_unit_handle_t m_adc_handle;
    adc_channel_t m_channel;
    
    static constexpr float B_COEFFICIENT = 3950.0f;
    static constexpr float NOMINAL_RESISTANCE = 10000.0f;
    static constexpr float NOMINAL_TEMPERATURE = 25.0f;
    static constexpr float SERIES_RESISTOR = 10000.0f;
};

} // namespace sensors

typedef struct {
    uint8_t type;
    float temperature;
} Termopacket_t;
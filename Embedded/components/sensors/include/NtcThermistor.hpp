#pragma once

#include <cstdint>
#include <optional>
#include <array>
#include "esp_adc/adc_oneshot.h"

namespace sensors {

/**
 * @namespace sensors::detail
 * @brief Internal namespace containing compile-time math utilities.
 * @details Isolated from the public API to prevent global namespace pollution.
 */
namespace detail {
    constexpr float B_COEFFICIENT = 3950.0f;       ///< Thermistor Beta coefficient
    constexpr float NOMINAL_RESISTANCE = 10000.0f; ///< Resistance at nominal temperature in Ohms
    constexpr float NOMINAL_TEMPERATURE = 25.0f;   ///< Nominal reference temperature in Celsius
    constexpr float SERIES_RESISTOR = 10000.0f;    ///< Resistance of the series voltage divider in Ohms

    /**
     * @brief Constexpr implementation of the natural logarithm using Taylor series.
     * @note Executed entirely at compile-time.
     * @param x Floating-point input value.
     * @return Natural logarithm of x (returns 0.0f if x <= 0.0f).
     */
    constexpr float cx_log(float x) {
        if (x <= 0.0f) return 0.0f;
        float result = 0.0f;
        float term = (x - 1.0f) / (x + 1.0f);
        float term2 = term * term;
        float num = term;
        for (int i = 1; i <= 31; i += 2) { 
            result += num / i;
            num *= term2;
        }
        return 2.0f * result;
    }

    /**
     * @brief Evaluates the Steinhart-Hart equation for a specific ADC raw reading.
     * @note Executed entirely at compile-time.
     * @param raw_val Raw 12-bit ADC reading (0-4095).
     * @return Calculated temperature in Celsius.
     */
    constexpr float calculate_steinhart(int raw_val) {
        if (raw_val <= 0 || raw_val >= 4095) return -273.15f;
        
        float resistance = SERIES_RESISTOR / ((4095.0f / static_cast<float>(raw_val)) - 1.0f);
        float steinhart = resistance / NOMINAL_RESISTANCE;
        steinhart = cx_log(steinhart);
        steinhart /= B_COEFFICIENT;
        steinhart += 1.0f / (NOMINAL_TEMPERATURE + 273.15f);
        steinhart = 1.0f / steinhart;
        return steinhart - 273.15f;
    }

    /**
     * @brief Generates a comprehensive Look-Up Table mapping ADC readings to Celsius.
     */
    constexpr std::array<float, 4096> generate_lut() {
        std::array<float, 4096> lut{};
        for (int i = 0; i < 4096; ++i) {
            lut[i] = calculate_steinhart(i);
        }
        return lut;
    }
} // namespace detail

/**
 * @class NtcThermistor
 * @brief Hardware interface for reading NTC thermistor temperatures via ESP32 ADC.
 */
class NtcThermistor {
public:
    explicit NtcThermistor(adc_oneshot_unit_handle_t adc_handle, adc_channel_t channel);
    bool init();

    /**
     * @brief Performs a hardware ADC read and retrieves the corresponding temperature.
     * @details Uses an O(1) array lookup from the precalculated compile-time LUT.
     * @return std::optional<float> containing the temperature in Celsius, or std::nullopt on hardware read failure.
     */
    [[nodiscard]] std::optional<float> readTemperatureCelsius();

private:
    adc_oneshot_unit_handle_t m_adc_handle;
    adc_channel_t m_channel;
    
    static constexpr std::array<float, 4096> LUT = detail::generate_lut();
};

} // namespace sensors
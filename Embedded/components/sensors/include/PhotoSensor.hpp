#pragma once

#include <cstdint>
#include <cstddef>
#include <optional>
#include <array>
#include "esp_adc/adc_oneshot.h"

namespace sensors {

namespace detail {
    constexpr std::size_t LUT_SIZE = 64;

    /**
     * @brief Generates a pre-calculated Look-Up Table at compile time.
     * @return std::array<float, LUT_SIZE> Array containing mapped percentage curves.
     */
    constexpr std::array<float, LUT_SIZE> generate_light_lut() {
        std::array<float, LUT_SIZE> lut{};
        for (std::size_t i = 0; i < lut.size(); ++i) {
            lut[i] = static_cast<float>(i * i) / 39.69f;
        }
        return lut;
    }
} // namespace detail

/**
 * @class Photoresistor
 * @brief Reads ambient light intensity and provides percentage values via linear interpolation.
 */
class Photoresistor {
public:
    /**
     * @brief Construct a new Photoresistor object.
     * @param adc_handle Valid handle to an initialized ADC oneshot unit.
     * @param channel Configured ADC channel connected to the voltage divider node.
     */
    explicit Photoresistor(adc_oneshot_unit_handle_t adc_handle, adc_channel_t channel);

    bool init();

    /**
     * @brief Reads raw ADC value and performs O(1) LUT interpolation to get light percentage.
     * @return std::optional<float> Calculated light percentage [0.0% - 100.0%], or std::nullopt on ADC read error.
     */
    [[nodiscard]] std::optional<float> readLightPercentage();

private:
    adc_oneshot_unit_handle_t m_adc_handle;
    adc_channel_t m_channel;

    /// @brief Compile-time generated LUT stored in ROM/Flash memory.
    static constexpr auto LUT = detail::generate_light_lut();
};

} // namespace sensors
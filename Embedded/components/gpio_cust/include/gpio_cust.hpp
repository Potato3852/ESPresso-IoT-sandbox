#pragma once
#include <cstdint>
#include <concepts>
#include "esp_attr.h"
#include "driver/gpio.h"

namespace HardcoreGPIO {

/**
 * @brief Represents the logical state of a GPIO pin.
 */
enum class Level : uint8_t {
    Low = 0,
    High = 1
};

/**
 * @brief Defines the operating mode of a GPIO pin.
 */
enum class Mode : uint8_t {
    Input,
    Output,
    OpenDrain
};

/**
 * @brief Specifies the internal pull-up/pull-down resistor configuration.
 */
enum class Pull : uint8_t {
    None,
    Up,
    Down
};

/**
 * @brief Defines the hardware interrupt trigger type.
 */
enum class IntrType : uint32_t {
    Disabled    = 0,
    RisingEdge  = 1,
    FallingEdge = 2,
    AnyEdge     = 3,
    LowLevel    = 4,
    HighLevel   = 5,
};

// === Register addresses ESP32-C3 ===
constexpr uint32_t GPIO_BASE            = 0x60004000;
constexpr uint32_t IO_MUX_BASE          = 0x60009000;
constexpr uint32_t GPIO_OUT_W1TS_REG    = GPIO_BASE + 0x0008;
constexpr uint32_t GPIO_OUT_W1TC_REG    = GPIO_BASE + 0x000C;
constexpr uint32_t GPIO_ENABLE_W1TS_REG = GPIO_BASE + 0x0024;
constexpr uint32_t GPIO_ENABLE_W1TC_REG = GPIO_BASE + 0x0028;
constexpr uint32_t GPIO_IN_REG          = GPIO_BASE + 0x003C;
constexpr uint32_t GPIO_STATUS_REG      = GPIO_BASE + 0x0044;
constexpr uint32_t GPIO_STATUS_W1TC_REG = GPIO_BASE + 0x004C;
constexpr uint32_t GPIO_PIN0_REG        = GPIO_BASE + 0x0074;
constexpr uint32_t IO_MUX_GPIO0_REG     = IO_MUX_BASE + 0x0004;

/**
 * @brief Concept ensuring the provided callable can be used as an ISR callback.
 * 
 * The callback must be invocable with zero arguments and return void.
 */
template<typename T>
concept IsrCallback = requires(T fn) {
    { fn() } -> std::same_as<void>;
};

/**
 * @brief Zero-cost abstraction HAL for ESP32-C3 GPIO manipulation.
 * 
 * @tparam PinNumber The physical GPIO pin number (0 to 21).
 */
template <uint8_t PinNumber>
class Gpio {
private:
    static_assert(PinNumber <= 21, "Invalid GPIO pin number for ESP32-C3!");
    static constexpr uint32_t BIT_MASK = 1UL << PinNumber;

    static void write_reg(uint32_t reg_addr, uint32_t value) noexcept {
        *reinterpret_cast<volatile uint32_t*>(reg_addr) = value;
    }
    static uint32_t read_reg(uint32_t reg_addr) noexcept {
        return *reinterpret_cast<volatile uint32_t*>(reg_addr);
    }
    
    static constexpr uint32_t PIN_CONFIG_REG = GPIO_PIN0_REG + (PinNumber * 4);
    static constexpr uint32_t IO_MUX_REG = IO_MUX_GPIO0_REG + (PinNumber * 4);

    static constexpr uint32_t PAD_DRIVER_BIT = 1UL << 2;
    static constexpr uint32_t PULL_DOWN_BIT  = 1UL << 7;
    static constexpr uint32_t PULL_UP_BIT    = 1UL << 8;
    static constexpr uint32_t FUN_IE_BIT     = 1UL << 9;
    static constexpr uint32_t MCU_SEL_MASK   = 0b111 << 12;
    static constexpr uint32_t MCU_SEL_GPIO   = 1UL << 12;

public:
    /**
     * @brief Initializes the GPIO pin with the specified mode and pull resistor.
     * 
     * @param mode Operating mode (default: Output).
     * @param pull Internal pull resistor configuration (default: None).
     */
    static void init(Mode mode = Mode::Output, Pull pull = Pull::None) {
        set_mode(mode);
        set_pull(pull);
    }

    /**
     * @brief Sets the operating mode of the GPIO pin.
     * @param mode Input, Output, or OpenDrain.
     */
    static void set_mode(Mode mode) noexcept {
        uint32_t pin_reg = read_reg(PIN_CONFIG_REG);
        uint32_t mux_reg = read_reg(IO_MUX_REG);

        mux_reg &= ~MCU_SEL_MASK;
        mux_reg |= MCU_SEL_GPIO;
        mux_reg |= FUN_IE_BIT;

        if (mode == Mode::Input) {
            write_reg(GPIO_ENABLE_W1TC_REG, BIT_MASK);
            pin_reg &= ~PAD_DRIVER_BIT;
        } else {
            write_reg(GPIO_ENABLE_W1TS_REG, BIT_MASK);
            if (mode == Mode::OpenDrain) {
                pin_reg |= PAD_DRIVER_BIT;
            } else {
                pin_reg &= ~PAD_DRIVER_BIT;
            }
        }

        write_reg(PIN_CONFIG_REG, pin_reg);
        write_reg(IO_MUX_REG, mux_reg);
    }

    /**
     * @brief Configures the internal pull-up/pull-down resistors via IO MUX.
     * @param pull None, Up, or Down.
     */
    static void set_pull(Pull pull) noexcept {
        uint32_t reg_val = read_reg(IO_MUX_REG);

        reg_val &= ~(PULL_UP_BIT | PULL_DOWN_BIT);

        if (pull == Pull::Up) {
            reg_val |= PULL_UP_BIT;
        } else if (pull == Pull::Down) {
            reg_val |= PULL_DOWN_BIT;
        }

        write_reg(IO_MUX_REG, reg_val);
    }

    //** @brief Sets the pin output to logical High (3.3V). */
    static void set_high() noexcept { write_reg(GPIO_OUT_W1TS_REG, BIT_MASK); }

    /** @brief Sets the pin output to logical Low (0V). */
    static void set_low() noexcept { write_reg(GPIO_OUT_W1TC_REG, BIT_MASK); }

    /** @brief Sets the pin to the specified logical level. */
    static void write(Level level) noexcept { (level == Level::High) ? set_high() : set_low(); }

    /** @brief Toggles the current logical output state of the pin. */
    static void toggle() noexcept { (read() == Level::High) ? set_low() : set_high(); }

    /**
     * @brief Reads the current logical level of the pin.
     * @return Level::High or Level::Low.
     */
    [[nodiscard]] static Level read() noexcept {
        uint32_t reg_value = read_reg(GPIO_IN_REG);
        return (reg_value & BIT_MASK) ? Level::High : Level::Low;
    }

    /** @brief Checks if the pin is currently High. */
    [[nodiscard]] static bool is_high() noexcept { return read() == Level::High; }

    /** @brief Checks if the pin is currently Low. */
    [[nodiscard]] static bool is_low() noexcept { return read() == Level::Low; }

    /**
     * @brief Configures the hardware interrupt trigger type for this pin.
     * @param type Trigger condition (e.g., RisingEdge, FallingEdge).
     */
    static void set_interrupt_type(IntrType type) {
        uint32_t reg_val = read_reg(PIN_CONFIG_REG);
        reg_val &= ~(0b111 << 7);
        reg_val |= (static_cast<uint32_t>(type) << 7);
        write_reg(PIN_CONFIG_REG, reg_val);
    }

    /**
     * @brief Checks if a hardware interrupt has been triggered on this pin.
     * @return True if the interrupt flag is set, false otherwise.
     */
    [[nodiscard]] static bool is_interrupt_triggered() {
        return (read_reg(GPIO_STATUS_REG) & BIT_MASK) != 0;
    }

    /**
     * @brief Clears the hardware interrupt flag.
     * @note MUST be called inside the ISR to prevent infinite interrupt loops.
     */
    static void clear_interrupt() {
        write_reg(GPIO_STATUS_W1TC_REG, BIT_MASK);
    }

    /**
     * @brief Compile-time generated proxy function for the ESP-IDF ISR service.
     * @note This function is loaded into IRAM for zero-latency execution.
     * 
     * @tparam Callback The user-defined lambda or function to execute.
     */
    template<auto Callback>
    static void IRAM_ATTR isr_proxy(void* arg) {
        Callback();
        clear_interrupt();
    }

    /**
     * @brief Attaches a compile-time callback to the GPIO hardware interrupt.
     * 
     * @tparam Callback A zero-argument callable satisfying IsrCallback concept.
     * @param type Trigger condition for the interrupt.
     */
    template<auto Callback>
    requires IsrCallback<decltype(Callback)>
    static void attach_interrupt(IntrType type) {
        set_interrupt_type(type);
        clear_interrupt();
        gpio_isr_handler_remove(static_cast<gpio_num_t>(PinNumber));
        gpio_isr_handler_add(static_cast<gpio_num_t>(PinNumber), isr_proxy<Callback>, nullptr);
    }
};

} // namespace HardcoreGPIO
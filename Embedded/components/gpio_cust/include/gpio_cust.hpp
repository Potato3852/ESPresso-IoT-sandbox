#pragma once
#include <cstdint>

namespace HardcoreGPIO {

enum class Level : uint8_t {
    Low = 0,
    High = 1
};

enum class Mode : uint8_t {
    Input,
    Output,
    OpenDrain
};

enum class Pull : uint8_t {
    None,
    Up,
    Down
};

// --- Register addresses ESP32-C3 ---
constexpr uint32_t GPIO_BASE            = 0x60004000;
constexpr uint32_t IO_MUX_BASE          = 0x60009000;
constexpr uint32_t GPIO_OUT_W1TS_REG    = GPIO_BASE + 0x0008;
constexpr uint32_t GPIO_OUT_W1TC_REG    = GPIO_BASE + 0x000C;
constexpr uint32_t GPIO_ENABLE_W1TS_REG = GPIO_BASE + 0x0024;
constexpr uint32_t GPIO_ENABLE_W1TC_REG = GPIO_BASE + 0x0028;
constexpr uint32_t GPIO_IN_REG          = GPIO_BASE + 0x003C;
constexpr uint32_t IO_MUX_GPIO0_REG     = IO_MUX_BASE + 0x0004;

template <uint8_t PinNumber>
class Gpio {
private:
    static_assert(PinNumber <= 21, "Invalid GPIO pin number for ESP32-C3!");
    static constexpr uint32_t BIT_MASK = 1UL << PinNumber;

    static void write_reg(uint32_t reg_addr, uint32_t value) {
        *reinterpret_cast<volatile uint32_t*>(reg_addr) = value;
    }
    static uint32_t read_reg(uint32_t reg_addr) {
        return *reinterpret_cast<volatile uint32_t*>(reg_addr);
    }
    
    static constexpr uint32_t IO_MUX_REG = IO_MUX_GPIO0_REG + (PinNumber * 4);
    static constexpr uint32_t PULL_UP_BIT   = 1UL << 7;
    static constexpr uint32_t PULL_DOWN_BIT = 1UL << 8;

public:
    // Pin Configuration
    static void init(Mode mode = Mode::Output, Pull pull = Pull::None) {
        set_mode(mode);
        set_pull(pull);
    }

    static void set_mode(Mode mode) {
        (mode == Mode::Output) ? write_reg(GPIO_ENABLE_W1TS_REG, BIT_MASK) : write_reg(GPIO_ENABLE_W1TC_REG, BIT_MASK);
    }

    static void set_pull(Pull pull) {
        uint32_t reg_val = read_reg(IO_MUX_REG);

        reg_val &= ~(PULL_UP_BIT | PULL_DOWN_BIT);

        if (pull == Pull::Up) {
            reg_val |= PULL_UP_BIT;
        } else if (pull == Pull::Down) {
            reg_val |= PULL_DOWN_BIT;
        }

        write_reg(IO_MUX_REG, reg_val);
    }

    // State Control
    static void set_high() {
        write_reg(GPIO_OUT_W1TS_REG, BIT_MASK);
    }

    static void set_low() {
        write_reg(GPIO_OUT_W1TC_REG, BIT_MASK);
    }

    static void write(Level level) {
        (level == Level::High) ? set_high() : set_low();
    }

    static void toggle() {
        (read() == Level::High) ? set_low() : set_high();
    }

    // State Read
    static Level read() {
        uint32_t reg_value = read_reg(GPIO_IN_REG);
        return (reg_value & BIT_MASK) ? Level::High : Level::Low;
    }

    static bool is_high() { return read() == Level::High; }
    static bool is_low()  { return read() == Level::Low; }
};

} // namespace HardcoreGPIO
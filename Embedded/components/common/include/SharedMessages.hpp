#pragma once
#include <cstdint>

namespace messages {

enum class PacketType : uint32_t {
    TEMPERATURE = 0,
    ALARM = 10,
};

enum class AlarmType : uint32_t {
    TestAlarm = 0,
};

/**
 * @struct SensorData
 * @brief Telemetry payload containing sensor readings.
 */
struct SensorData {
    float temperature_c;    ///< Temperature in Celsius from NTC thermistor
    float light_percent;    ///< Ambient light intensity in % from LDR
    uint32_t timestamp_ms;  ///< Time of reading from system uptime
};

/**
 * @struct AlarmData
 * @brief Alarm payload triggered by hardware button ISR.
 */
struct AlarmData {
    char task_name[16];
    AlarmType reason;
};

/**
 * @struct UnifiedPacket
 * @brief Tagged union wrapper for FreeRTOS queue transmission.
 */
struct UnifiedPacket {
    PacketType type;
    union {
        SensorData sensor;
        AlarmData  alarm;
    } payload;
};

} // namespace messages
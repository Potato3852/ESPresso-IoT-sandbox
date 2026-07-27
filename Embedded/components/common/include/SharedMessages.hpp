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

struct SensorData {
    float value;
    uint32_t timestamp;
};

struct AlarmData {
    char task_name[16];
    AlarmType reason;
};


struct UnifiedPacket {
    PacketType type;
    union {
        SensorData sensor;
        AlarmData alarm;
    } payload;
};

} // namespace messages
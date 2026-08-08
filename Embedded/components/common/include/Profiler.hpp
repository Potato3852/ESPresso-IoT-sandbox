/**
 * @file Profiler.hpp
 * @brief Cycle-accurate execution profiler for ESP32 RISC-V architectures.
 * @details Provides zero-cost abstraction for reading hardware CPU cycle counters
 *          and an RAII-based scope measurement tool.
 */

#pragma once
#include <cstdint>
#include "esp_log.h"
#include "esp_cpu.h"

namespace utils {

/**
 * @class RiscvProfiler
 * @brief Low-level interface for reading hardware performance counter registers.
 */
class RiscvProfiler {
public:
    [[gnu::always_inline]] static inline uint32_t get_cycle_count() noexcept {
        return esp_cpu_get_cycle_count();
    }
};

/**
 * @class ScopedProfiler
 * @brief RAII guard for measuring the execution duration of a code block in CPU cycles.
 * @details Records start cycles upon construction and logs the delta on destruction when leaving scope.
 */
class ScopedProfiler{
private:
    const char* TAG = "PROFILER"; ///< Logging tag used by ESP_LOGI
    
    const char* m_name;
    uint32_t m_start_cycles;

public:
    /**
     * @brief Constructs a profiler instance and starts cycle accumulation.
     * @param name Descriptive label for the code scope being measured.
     */
    explicit ScopedProfiler(const char* name) noexcept : 
        m_name(name), m_start_cycles(RiscvProfiler::get_cycle_count()) {}

    /**
     * @brief Destructor that calculates total elapsed cycles and logs the profiling results.
     */
    ~ScopedProfiler() {
        ESP_LOGI(TAG, "[%s] Ticks: %lu", m_name,RiscvProfiler::get_cycle_count() - m_start_cycles);
    }

    ScopedProfiler(const ScopedProfiler&) = delete;
    ScopedProfiler& operator=(const ScopedProfiler&) = delete;
};

} // namespace utils
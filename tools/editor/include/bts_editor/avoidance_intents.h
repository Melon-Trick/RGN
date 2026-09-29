#pragma once
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>

#include <array>
#include <cstddef>

namespace bts_editor {
enum class AvoidanceIntentMode {
    reactiveOnly,
    certifiedRecovery
};
struct AvoidanceIntentPolicy {
    AvoidanceIntentMode mode{AvoidanceIntentMode::certifiedRecovery};
    beyond_the_stars::AvoidanceIntentSettings settings;
};
struct AvoidanceIntentAudit {
    std::array<std::size_t, 4> admissions{};
    std::array<std::size_t, 10> outcomes{};
    std::size_t forecastSteps{}, pairChecks{}, peakRetainedBytes{}, pacedRefusals{};
    beyond_the_stars::AvoidanceIntentResult last;
    void observe(const beyond_the_stars::AvoidanceIntentResult& value) {
        last = value;
        ++admissions[static_cast<std::size_t>(value.admission)];
        ++outcomes[static_cast<std::size_t>(value.status)];
        forecastSteps += value.forecastSteps;
        pairChecks += value.pairChecks;
        if (value.reusedRefusal)
            ++pacedRefusals;
        if (value.retainedBytes > peakRetainedBytes)
            peakRetainedBytes = value.retainedBytes;
    }
};
} // namespace bts_editor

#pragma once
#include <chrono>
#include <ratio>
namespace rgn_editor {
/// Fixed Studio simulation clock and schema 1-3 timing contract. Changing this cadence
/// requires an explicit scene migration; reservation departure cadence is configured separately.
inline constexpr float simulationStepSeconds = 1.F / 60.F;

inline double elapsedMilliseconds(std::chrono::steady_clock::time_point start) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start)
        .count();
}
} // namespace rgn_editor

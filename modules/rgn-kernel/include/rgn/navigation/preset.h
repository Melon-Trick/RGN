// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <cstddef>
#include <variant>

namespace rgn {
// Select one policy at profile construction. All dimensions use the host's
// units. No preset grants request permissions or stores runtime state.
namespace navigationPresets {
struct Balanced {};
struct Responsive {
    std::size_t maximumSmoothingAttempts;
};
struct Tolerances {
    double position, velocity, time;
};
struct Precise {
    Tolerances requested, observationResolution;
};
struct Natural {};
struct Fastest {};
struct LowMemory {
    std::size_t searchBytes, sequenceScratchBytes, sequenceRetainedBytes, pathBytes;
};
}
using NavigationPreset = std::variant<navigationPresets::Balanced,
                                      navigationPresets::Responsive,
                                      navigationPresets::Precise,
                                      navigationPresets::Natural,
                                      navigationPresets::Fastest,
                                      navigationPresets::LowMemory>;
} // namespace rgn

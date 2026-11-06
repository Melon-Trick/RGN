// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/world/geometry.h>

namespace rgn {
struct PlanarControlSettings {
    Vec3 up;
    double minimumPlanarFraction, tieTolerance;
    bool diagonal;
    [[nodiscard]] bool valid() const noexcept;
};
enum class PlanarControlStatus {
    ready,
    neutral,
    invalidView,
    invalidInput,
    invalidSettings
};
struct PlanarControlAxes {
    int longitudinal, lateral; // -1, 0 or 1 along forward and right.
};
struct PlanarControlFrame {
    Vec3 forward, right;
    [[nodiscard]] Vec3 direction(PlanarControlAxes) const noexcept;
};
struct PlanarControlSelection {
    PlanarControlStatus status;
    PlanarControlAxes axes{};
    PlanarControlFrame frame{};
};
// Quantize a world direction relative to an effective view. The host owns
// observation freshness, associations, action application and actual motion.
[[nodiscard]] PlanarControlSelection
selectPlanarControls(Vec3 desired, Vec3 viewForward, const PlanarControlSettings&) noexcept;
} // namespace rgn

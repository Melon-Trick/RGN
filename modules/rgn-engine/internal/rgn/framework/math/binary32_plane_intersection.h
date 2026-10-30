#pragma once

#include <optional>

namespace rgn::framework_detail {
// Synchronous value proof for a segment/axis-plane construction. Admission
// requires finite IEEE binary32/64, nearest rounding and gradual subnormals.
// The caller preserves that environment until use; no callback may intervene.
// coordinate() returns the correctly rounded binary32 rational intersection,
// or absent for invalid/non-straddling input/unsupported arithmetic. Endpoints
// and constant components are preserved. No allocation, host/world ownership,
// retained storage, rounding-mode mutation or navigation policy.
class Binary32PlaneIntersection {
public:
    [[nodiscard]] static std::optional<Binary32PlaneIntersection> admit() noexcept;
    [[nodiscard]] std::optional<float>
    coordinate(float axisA, float axisB, float valueA, float valueB, float plane) const noexcept;

private:
    Binary32PlaneIntersection() = default;
};
} // namespace rgn::framework_detail

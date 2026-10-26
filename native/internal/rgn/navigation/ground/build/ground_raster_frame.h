#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>

namespace rgn::ground::build_detail {

// Immutable planar phase; vertical bounds remain explicit snapshot inputs.
struct RasterFrame {
    float x{};
    float y{};
};

struct RasterBuildBounds {
    Aabb bounds{};
    float cellSize{};
    GroundBuildStatus status{GroundBuildStatus::invalidInput};
};

// Outward lattice selection plus binary32 endpoint rounding; a structural enclosure
// bound, not a configurable capture distance. Preparation verifies it before success.
inline constexpr double maximumRasterEnclosureCellSteps = 2.0;

// Pure checked enclosure under one accepted policy: no callbacks, allocation,
// publication or retained state. Unsupported precision and user quota refusals
// stay distinct. Both success bounds and failure/empty raw bounds enclose raw.
[[nodiscard]] RasterBuildBounds prepareRasterBounds(Aabb raw,
                                                    RasterFrame frame,
                                                    const GroundBuildSettings& settings) noexcept;

} // namespace rgn::ground::build_detail

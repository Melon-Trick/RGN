#pragma once

#include <rgn/navigation/foundation/navigation_types.h>

#include <cmath>
#include <cstddef>
#include <optional>
#include <span>

namespace rgn::planning_detail {
/// Immutable body observations and requested regions borrowed for one group layout.
/// start/goal are host origins; centerOffset/radius bound the body's occupied sphere.
/// Precision, margin and alternative count come from the owning public configuration.
struct ArrivalLayoutOccupant {
    Vec3 start, goal, centerOffset;
    float radius{};
    Vec3 up{};
    float arrivalTolerance{}, waypointTolerance{};
};
struct ArrivalSubset {
    Vec3 position;
    float tolerance{};
};
struct ArrivalLayoutContext {
    std::span<const ArrivalLayoutOccupant> occupants;
    std::size_t self{}, option{}, maximumOptions{};
    float margin{};
};
enum class ArrivalLayoutStatus {
    success,
    unavailable,
    invalidInput
};
struct ArrivalLayoutResult {
    ArrivalLayoutStatus status{ArrivalLayoutStatus::invalidInput};
    std::optional<ArrivalSubset> subset;
};
/// Synchronous allocation-free geometric proposal; inputs are never modified or retained.
/// Positive option indices are less than maximumOptions; zero belongs to the consumer's
/// original route. Every successful subset fits the requested region. Terrain, execution,
/// body separation and eventual arrival still require the owning planner's certification.
/// A finite layout can refuse a feasible packing; it is not a complete packing solver.
using ArrivalLayoutStrategy = ArrivalLayoutResult (*)(const ArrivalLayoutContext&) noexcept;
/// Intrinsic tangent grid, geometry-ordered within exact common-goal/up groups.
/// The consumer checks domain/moving-frame capabilities before invoking this pure kernel.
[[nodiscard]] ArrivalLayoutResult gridArrivalLayout(const ArrivalLayoutContext&) noexcept;
/// Closed containment in double precision, independent from routing and admission.
[[nodiscard]] inline bool arrivalSubsetFits(const ArrivalSubset& region,
                                            const ArrivalSubset& subset) noexcept {
    if (!region.position.finite() || !subset.position.finite() || !std::isfinite(region.tolerance)
        || !std::isfinite(subset.tolerance) || subset.tolerance <= 0
        || region.tolerance < subset.tolerance)
        return false;
    const double x =
        static_cast<double>(region.position.x) - static_cast<double>(subset.position.x);
    const double y =
        static_cast<double>(region.position.y) - static_cast<double>(subset.position.y);
    const double z =
        static_cast<double>(region.position.z) - static_cast<double>(subset.position.z);
    const double room =
        static_cast<double>(region.tolerance) - static_cast<double>(subset.tolerance);
    return x * x + y * y + z * z <= room * room;
}
} // namespace rgn::planning_detail

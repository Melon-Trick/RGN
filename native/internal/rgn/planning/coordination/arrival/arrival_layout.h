#pragma once

#include <rgn/planning/coordination/navigation_arrival_layout.h>

#include <cmath>
#include <cstddef>

namespace rgn::planning_detail {
using ArrivalLayoutOccupant = NavigationArrivalLayoutParticipant;
using ArrivalSubset = NavigationArrivalSubset;
using ArrivalLayoutStatus = NavigationArrivalLayoutStatus;
using ArrivalLayoutResult = NavigationArrivalLayoutResult;
struct ArrivalLayoutContext {
    NavigationArrivalParticipants occupants;
    std::size_t self{}, option{}, maximumOptions{};
    float margin{};
};
/// Allocation-free, synchronous proposal over an immutable borrowed observation port.
/// The owner supplies all settings and certifies terrain, execution and publication.
using ArrivalLayoutStrategy = ArrivalLayoutResult (*)(const ArrivalLayoutContext&) noexcept;
/// Intrinsic tangent grid, geometry-ordered within exact common-goal/up groups.
/// The consumer checks domain/moving-frame capabilities before invoking this pure kernel.
[[nodiscard]] ArrivalLayoutResult gridArrivalLayout(const ArrivalLayoutContext&) noexcept;
/// Closed containment in double precision, independent from routing and admission.
/// Zero subset radius represents a point. Positive execution subsets use the
/// stricter wrapper below, preserving their existing validity contract.
[[nodiscard]] inline bool arrivalEnvelopeFits(const ArrivalSubset& region,
                                              const ArrivalSubset& subset) noexcept {
    if (!region.position.finite() || !subset.position.finite() || !std::isfinite(region.tolerance)
        || !std::isfinite(subset.tolerance) || subset.tolerance < 0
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
[[nodiscard]] inline bool arrivalSubsetFits(const ArrivalSubset& region,
                                            const ArrivalSubset& subset) noexcept {
    return subset.tolerance > 0 && arrivalEnvelopeFits(region, subset);
}
} // namespace rgn::planning_detail

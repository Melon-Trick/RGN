#pragma once
#include <rgn/planning/coordination/arrival/arrival_layout.h>
#include <rgn/planning/coordination/navigation_arrival_placement.h>

#include <cstddef>
#include <memory_resource>
#include <span>

namespace rgn::planning_detail {
struct ArrivalPlacementRecord {
    NavigationArrivalLayoutParticipant participant;
    NavigationArrivalSubset subset;
    std::size_t original{};
};
/// Private synchronous strategy port. Records are admitted, owned scratch; implementations
/// prepare all subsets without publishing. Execution interruptions propagate as PathStatus.
struct ArrivalPlacementContext {
    std::span<ArrivalPlacementRecord> records;
    std::size_t option{}, maximumOptions{};
    float margin{};
    std::pmr::memory_resource& memory;
    const QueryControl& execution;
};
using ArrivalPlacementStrategy = PathStatus (*)(const ArrivalPlacementContext&);
/// Common borrowed record reader, finite proposal preparation and interruption checks.
[[nodiscard]] NavigationArrivalParticipants
arrivalPlacementParticipants(std::span<const ArrivalPlacementRecord> records) noexcept;
void checkArrivalPlacementExecution(const QueryControl& execution);
[[nodiscard]] PathStatus prepareArrivalPlacementGeometry(const ArrivalPlacementContext& context,
                                                         ArrivalLayoutStrategy strategy);
[[nodiscard]] PathStatus prepareGridArrivalPlacement(const ArrivalPlacementContext& context);
[[nodiscard]] PathStatus prepareMinimumCostPerimeter(const ArrivalPlacementContext& context);
/// Pure perimeter proposal; physical routing/containment after projection remain with the owner.
[[nodiscard]] ArrivalLayoutResult perimeterArrivalLayout(const ArrivalLayoutContext&) noexcept;
} // namespace rgn::planning_detail

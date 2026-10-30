#include <rgn/framework/assignment/linear_assignment_contract.h>
#include <rgn/framework/assignment/linear_assignment_workspace.h>
#include <rgn/framework/assignment/primal_dual_assignment.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/arrival/arrival_layout.h>
#include <rgn/planning/coordination/arrival/arrival_placement.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <memory_resource>
#include <numeric>
#include <tuple>
#include <vector>

namespace rgn::planning_detail {
namespace {
auto positionKey(Vec3 value) noexcept {
    return std::tuple{value.x, value.y, value.z};
}
auto groupKey(const NavigationArrivalLayoutParticipant& value) noexcept {
    return std::tuple{positionKey(value.goal), positionKey(value.up.normalized(0))};
}
struct PlacementCosts {
    const ArrivalPlacementContext& context;
    const std::pmr::vector<std::size_t>& columns;
    void check() const {
        checkArrivalPlacementExecution(context.execution);
    }
    [[nodiscard]] double cost(std::size_t row, std::size_t column) const noexcept {
        const auto& actor = context.records[row].participant;
        const auto& slot = context.records[columns[column]];
        const ArrivalSubset target{slot.subset.position, actor.waypointTolerance};
        if (groupKey(actor) != groupKey(slot.participant)
            || !arrivalSubsetFits({actor.goal, actor.arrivalTolerance}, target))
            return std::numeric_limits<double>::infinity();
        const double x =
            static_cast<double>(actor.start.x) - static_cast<double>(target.position.x);
        const double y =
            static_cast<double>(actor.start.y) - static_cast<double>(target.position.y);
        const double z =
            static_cast<double>(actor.start.z) - static_cast<double>(target.position.z);
        return x * x + y * y + z * z;
    }
};
} // namespace
PathStatus prepareMinimumCostPerimeter(const ArrivalPlacementContext& context) {
    const auto geometry = prepareArrivalPlacementGeometry(context, &perimeterArrivalLayout);
    if (geometry != PathStatus::success)
        return geometry;
    // Canonical row/column orders make exact-cost ties independent of host input order.
    std::ranges::sort(context.records, [](const auto& a, const auto& b) {
        return std::tuple{groupKey(a.participant), positionKey(a.participant.start)}
               < std::tuple{groupKey(b.participant), positionKey(b.participant.start)};
    });
    std::pmr::vector<std::size_t> columns(context.records.size(), &context.memory);
    std::iota(columns.begin(), columns.end(), std::size_t{});
    std::ranges::sort(columns, [&](std::size_t a, std::size_t b) {
        return std::tuple{groupKey(context.records[a].participant),
                          positionKey(context.records[a].subset.position)}
               < std::tuple{groupKey(context.records[b].participant),
                            positionKey(context.records[b].subset.position)};
    });
    const auto extent =
        framework_detail::LinearAssignmentExtent::admit(columns.size(), columns.size());
    if (!extent)
        return PathStatus::budgetExceeded;
    framework_detail::LinearAssignmentWorkspace<std::pmr::polymorphic_allocator<std::byte>> work(
        *extent, &context.memory);
    PlacementCosts costs{context, columns};
    const auto matching = framework_detail::PrimalDualAssignment{}(costs, work);
    if (matching == framework_detail::LinearAssignmentStatus::nonFinitePotential)
        return PathStatus::invalidRequest;
    if (matching != framework_detail::LinearAssignmentStatus::complete)
        return PathStatus::noPath;
    // Keep proposals immutable while materializing the permutation; no cost matrix is stored.
    std::pmr::vector<ArrivalSubset> assigned(context.records.size(), &context.memory);
    for (std::size_t j = 1; j <= columns.size(); ++j) {
        const auto row = work.owner[j] - 1;
        assigned[row] = {context.records[columns[j - 1]].subset.position,
                         context.records[row].participant.waypointTolerance};
    }
    for (std::size_t i = 0; i < assigned.size(); ++i)
        context.records[i].subset = assigned[i];
    return PathStatus::success;
}
} // namespace rgn::planning_detail

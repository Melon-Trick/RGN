#include <rgn/framework/dispatch/static_algorithm_table.h>
#include <rgn/framework/memory/budget_memory_resource.h>
#include <rgn/framework/memory/peak_budget_memory_resource.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/planning/coordination/arrival/arrival_layout.h>
#include <rgn/planning/coordination/arrival/arrival_placement.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>
#include <rgn/planning/coordination/navigation_arrival_placement.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/core/query_options.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <memory_resource>
#include <new>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace rgn::planning_detail {
namespace {
struct InterruptedPlacement {
    PathStatus status;
};
std::optional<NavigationArrivalLayoutParticipant> readPlacementRecord(const void* data,
                                                                      std::size_t index) noexcept {
    return static_cast<const ArrivalPlacementRecord*>(data)[index].participant;
}
bool validParticipant(const NavigationArrivalLayoutParticipant& value) noexcept {
    return value.start.finite() && value.goal.finite() && value.centerOffset.finite()
           && value.up.finite() && value.up.normalized(0) != Vec3{} && std::isfinite(value.radius)
           && value.radius >= 0 && std::isfinite(value.arrivalTolerance)
           && value.arrivalTolerance > 0 && std::isfinite(value.waypointTolerance)
           && value.waypointTolerance > 0;
}
const ArrivalPlacementStrategy* strategyFor(NavigationArrivalPlacementAlgorithm algorithm) {
    static constexpr foundation_detail::StaticAlgorithmTable strategies(std::array{
        std::pair{NavigationArrivalPlacementAlgorithm::tangentGrid, &prepareGridArrivalPlacement},
        std::pair{NavigationArrivalPlacementAlgorithm::minimumCostPerimeter,
                  &prepareMinimumCostPerimeter}});
    return strategies.find(algorithm);
}
PathStatus preparePlacement(const ArrivalPlacementStrategy strategy,
                            NavigationArrivalParticipants participants,
                            NavigationArrivalPlacementOutput output,
                            std::size_t option,
                            std::size_t maximumOptions,
                            float margin,
                            std::pmr::memory_resource& memory,
                            const QueryControl& execution) {
    checkArrivalPlacementExecution(execution);
    std::pmr::vector<ArrivalPlacementRecord> records(&memory);
    if (participants.size() > records.max_size())
        return PathStatus::budgetExceeded;
    records.reserve(participants.size());
    for (std::size_t i = 0; i < participants.size(); ++i) {
        checkArrivalPlacementExecution(execution);
        const auto value = participants.at(i);
        if (!value || !validParticipant(*value))
            return PathStatus::invalidRequest;
        records.push_back({*value, {}, i});
    }
    const auto status = strategy({records, option, maximumOptions, margin, memory, execution});
    if (status != PathStatus::success)
        return status;
    checkArrivalPlacementExecution(execution);
    for (const auto& record : records)
        output.write(record.original, record.subset);
    return PathStatus::success;
}
} // namespace
NavigationArrivalParticipants
arrivalPlacementParticipants(std::span<const ArrivalPlacementRecord> records) noexcept {
    return {records.data(), records.size(), &readPlacementRecord};
}
void checkArrivalPlacementExecution(const QueryControl& execution) {
    const auto status = query_detail::interruptionStatus(execution);
    if (status != PathStatus::success)
        throw InterruptedPlacement{status};
}
PathStatus prepareArrivalPlacementGeometry(const ArrivalPlacementContext& context,
                                           ArrivalLayoutStrategy strategy) {
    const auto participants = arrivalPlacementParticipants(context.records);
    for (std::size_t i = 0; i < context.records.size(); ++i) {
        checkArrivalPlacementExecution(context.execution);
        const auto proposal =
            strategy({participants, i, context.option, context.maximumOptions, context.margin});
        if (proposal.status != ArrivalLayoutStatus::success || !proposal.subset)
            return proposal.status == ArrivalLayoutStatus::unavailable ? PathStatus::noPath
                                                                       : PathStatus::invalidRequest;
        context.records[i].subset = *proposal.subset;
    }
    return PathStatus::success;
}
} // namespace rgn::planning_detail

namespace rgn {
NavigationArrivalPlacementResult
prepareNavigationArrivalPlacement(NavigationArrivalPlacementAlgorithm algorithm,
                                  NavigationArrivalParticipants participants,
                                  NavigationArrivalPlacementOutput output,
                                  std::size_t option,
                                  std::size_t maximumOptions,
                                  float margin,
                                  RetainedMemoryBudget& budget,
                                  const QueryControl& execution) {
    using namespace planning_detail;
    NavigationArrivalPlacementResult result{PathStatus::invalidRequest, budget.used()};
    const auto strategy = strategyFor(algorithm);
    if (!strategy || !participants.size() || !output.valid() || output.size() != participants.size()
        || !option || option >= maximumOptions || !std::isfinite(margin) || margin < 0)
        return result;
    if (participants.size() > budget.maximum() / sizeof(ArrivalPlacementRecord)) {
        result.status = PathStatus::budgetExceeded;
        return result;
    }
    try {
        foundation_detail::BudgetMemoryResource local(budget);
        std::optional<foundation_detail::BudgetMemoryResource> shared;
        if (execution.memoryBudget && execution.memoryBudget.get() != &budget)
            shared.emplace(*execution.memoryBudget,
                           foundation_detail::BudgetMemoryResource::Reclamation::forbidden,
                           &local);
        foundation_detail::PeakBudgetMemoryResource memory(
            shared ? *shared : local, budget, result.peakBytes);
        result.status = preparePlacement(
            *strategy, participants, output, option, maximumOptions, margin, memory, execution);
    } catch (const InterruptedPlacement& interrupted) {
        result.status = interrupted.status;
    } catch (const std::bad_alloc&) {
        result.status = PathStatus::budgetExceeded;
    }
    return result;
}
} // namespace rgn

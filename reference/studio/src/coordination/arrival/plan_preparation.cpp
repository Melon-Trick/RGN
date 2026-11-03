#include "plan_preparation.h"

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/agent/controller_identifier_storage.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>

#include <memory>
#include <span>
#include <utility>

namespace rgn_editor::arrival_detail {
bool supportsSourceQuery(const rgn::QueryOptions& query) noexcept {
    // The visibility graph minimizes geometric length, without heading states or
    // original terrain cost metadata. Additive zero weights disable those costs;
    // they are mathematical identities, not copied configuration defaults.
    // Refuse requirements this adapter cannot preserve before braking or staging.
    const auto& traversal = query.traversal;
    return query.search.algorithm != rgn::SearchAlgorithm::kinematicAStar && !query.policies.generic
           && !query.policies.queryFilter && !query.policies.heuristicCalculator
           && !query.policies.traversalCostCalculator && !query.kinematic.requireGoalDirection
           && traversal.clearanceWeight == 0 && traversal.fixedTraversalCost == 0
           && traversal.slopeWeight == 0 && traversal.actionWeight == 0;
}
namespace {
rgn::PathStatus preparationPathStatus(rgn::MovementPreparationStatus status) noexcept {
    using rgn::MovementPreparationStatus;
    using rgn::PathStatus;
    switch (status) {
        case MovementPreparationStatus::success:
            return PathStatus::success;
        case MovementPreparationStatus::noPath:
            return PathStatus::noPath;
        case MovementPreparationStatus::budgetExceeded:
            return PathStatus::budgetExceeded;
        case MovementPreparationStatus::staleSource:
            return PathStatus::staleVolume;
        case MovementPreparationStatus::cancelled:
            return PathStatus::cancelled;
        case MovementPreparationStatus::timedOut:
            return PathStatus::timedOut;
        case MovementPreparationStatus::invalidRequest:
        case MovementPreparationStatus::unsupportedPlan:
        case MovementPreparationStatus::unclassifiedRefusal:
            return PathStatus::invalidRequest;
    }
    return PathStatus::invalidRequest;
}
} // namespace
rgn::PathStatus admitArrivalIdentifiers(const rgn::NavigationAgentProfile& agent,
                                        PreparedArrivalPlan& work,
                                        const std::shared_ptr<rgn::RetainedMemoryBudget>& budget) {
    const auto bytes = rgn::motion_detail::controllerIdentifierStorage(agent);
    if (!bytes || *bytes > budget->maximum()
        || sizeof(rgn::RetainedMemoryBudget::Reservation) > budget->maximum() - *bytes)
        return rgn::PathStatus::budgetExceeded;
    auto identifiers = budget->tryReserve(*bytes + sizeof(rgn::RetainedMemoryBudget::Reservation));
    if (!identifiers)
        return rgn::PathStatus::budgetExceeded;
    work.identifiers =
        std::make_unique<rgn::RetainedMemoryBudget::Reservation>(std::move(*identifiers));
    return rgn::PathStatus::success;
}
rgn::PathStatus prepareArrivalMovement(PreparedArrivalPlan& work,
                                       const rgn::MovementState& initial,
                                       rgn::Vec3 centerOffset,
                                       std::span<const rgn::MovementPredictionMode> modes,
                                       ArrivalForecastWork& forecasts,
                                       const rgn::QueryControl& execution,
                                       const std::shared_ptr<rgn::RetainedMemoryBudget>& budget) {
    if (!work.controller || !budget || execution.memoryBudget != budget)
        return rgn::PathStatus::invalidRequest;
    if (forecasts.steps >= forecasts.maximumSteps) {
        forecasts.last.emplace().status = rgn::MovementPreparationStatus::budgetExceeded;
        return rgn::PathStatus::budgetExceeded;
    }
    rgn::NavigationMotionScheduleSettings settings;
    // There is no dwell/occupancy request. The remaining allowance covers ALL
    // trials and cohort members, including earlier braking preview work.
    settings.step(forecasts.timeStep)
        .steps(forecasts.maximumSteps - forecasts.steps)
        .offset(centerOffset)
        .hold(0);
    const auto result =
        rgn::prepareMovementController(*work.controller, initial, modes, settings, execution);
    forecasts.last = result.diagnostics();
    forecasts.steps += result.diagnostics().physicalSteps;
    forecasts.attempts += result.diagnostics().attempts;
    if (!result)
        return preparationPathStatus(result.diagnostics().status);
    PreparedArrivalPlan selected;
    if (const auto status = admitArrivalIdentifiers(result.controller()->agent(), selected, budget);
        status != rgn::PathStatus::success)
        return status;
    selected.controller = rgn::snapshotMotionController(*result.controller());
    if (!selected.controller)
        return rgn::PathStatus::invalidRequest;
    // I identifiers: O(I) time/storage for this independent initial snapshot, with
    // old/new/result identifiers admitted concurrently. Native forecasting retains
    // its O(steps*controller/oracle work) contract. Geometry is shared, not refitted.
    // Two O(1) nonthrowing swaps transfer private ownership; selected destroys the
    // old controller BEFORE its lease. Allocations/destruction/callback costs are
    // separate. This is a lifetime/admission guarantee, not a CPU speedup.
    work.controller.swap(selected.controller);
    work.identifiers.swap(selected.identifiers);
    return rgn::PathStatus::success;
}
} // namespace rgn_editor::arrival_detail

#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_state.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/framework/memory/shared_budget_allocator.h>

#include <cstddef>
#include <mutex>
#include <optional>
#include <span>

#include "rgn/engine/navigation_engine_types.h"
#include "rgn/motion/control/navigation_moving_formation.h"
#include "rgn/motion/control/navigation_reservation_recovery.h"
#include "rgn/navigation/foundation/navigation_transform.h"
#include "rgn/planning/coordination/navigation_reservations.h"
#include "rgn/planning/core/navigation_pathing_types.h"
#include "rgn/planning/core/query_options.h"

namespace rgn {
namespace {
using Observation = NavigationReservationObservation<NavigationAgentHandle>;
using foundation_detail::SharedBudgetAllocator;
using foundation_detail::SharedBudgetVector;
std::optional<SharedBudgetVector<Observation>> observationsFor(
    engine_detail::NavigationEngineState& state,
    std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations,
    const QueryControl& execution) {
    SharedBudgetVector<Observation> group{
        SharedBudgetAllocator<Observation>{execution.memoryBudget.get()}};
    group.reserve(observations.size());
    for (const auto& observation : observations) {
        // These capabilities are refused by the Service. Reject before copying a host
        // callable under operationMutex, including its user-defined copy/destruction.
        if (observation.dynamics || observation.actionPrediction)
            return std::nullopt;
        const auto binding = state.agents.resolve(observation.agent);
        if (!binding || !binding->runtime || binding->runtime->pendingRepath
            || binding->runtime->asyncRequest.load() || binding->runtime->destinations.size() != 1)
            return std::nullopt;
        group.push_back({binding->serviceAgent,
                         observation.observed,
                         observation.dynamics,
                         observation.actionPrediction});
    }
    return group;
}
} // namespace
NavigationServiceMovingFormation NavigationEngine::prepareMovingFormation(
    NavigationReservations& table,
    std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations,
    std::span<const NavigationTransform> guide,
    const NavigationMovingFormationSettings& settings,
    const QueryControl& execution) {
    if (!implementation_)
        return {};
    std::scoped_lock lock(implementation_->operationMutex);
    auto control = execution;
    if (!control.memoryBudget && implementation_->retention->retainedBudget)
        control.memoryBudget = implementation_->retention->retainedBudget;
    auto group = observationsFor(*implementation_, observations, control);
    if (!group)
        return {};
    auto result =
        implementation_->service.prepareMovingFormation(table, *group, guide, settings, control);
    if (result.timeline().status == PathStatus::success)
        for (std::size_t index = 0; index < observations.size(); ++index) {
            auto binding = implementation_->agents.resolve(observations[index].agent);
            // Retarget the admitted existing single destination without an allocation.
            static_cast<void>(binding->runtime->destinations.retarget(
                result.timeline().tracks[index].points.back().position));
        }
    return result;
}
NavigationMovingFormationStep NavigationEngine::updateMovingFormation(
    NavigationServiceMovingFormation& formation,
    std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations,
    const QueryControl& execution) {
    if (!implementation_)
        return NavigationMovingFormationStep{};
    std::scoped_lock lock(implementation_->operationMutex);
    auto control = execution;
    if (!control.memoryBudget && implementation_->retention->retainedBudget)
        control.memoryBudget = implementation_->retention->retainedBudget;
    auto group = observationsFor(*implementation_, observations, control);
    if (!group)
        return NavigationMovingFormationStep{};
    return implementation_->service.updateMovingFormation(formation, *group, control);
}
} // namespace rgn

#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_formation.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <cstddef>
#include <memory>
#include <span>
#include <utility>

#include <bts_editor/actors/runtime/actor_state.h>
#include <bts_editor/retained_routing.h>
#include <bts_editor/runner.h>
#include <bts_editor/scene/document.h>

namespace bts_editor {
using namespace beyond_the_stars;
bool Runner::prepareFormationCosts(const Document& document,
                                   std::span<const std::size_t> indices,
                                   std::span<const NavigationFormationAgent> agents,
                                   std::span<const NavigationFormationSlot> slots) {
    const auto rejected = [&](PathStatus status, const char* reason) {
        formationResult.status = status;
        message = reason;
        return false;
    };
    // One destination at a time bounds scratch to a single retained context. The native
    // routing service validates profile/policy/algorithm compatibility before every reuse.
    // Forecasts and physical state remain private to each agent/slot pair.
    for (std::size_t column = 0; column < slots.size(); ++column) {
        const auto& slot = slots[column];
        if (!slot.valid())
            return rejected(PathStatus::invalidRequest, "Formation : place invalide");
        std::shared_ptr<RetainedActorRouting> routing;
        for (std::size_t row = 0; row < indices.size(); ++row) {
            const auto index = indices[row];
            const auto& live = actors_[index];
            const auto& definition = document.actors[index];
            formationFailedAgent = index + 1;
            formationFailedSlot = slot.id;
            if (slot.clearance < agents[row].radius)
                continue;
            ActorState candidate;
            candidate.position = live.position;
            candidate.velocity = live.velocity;
            candidate.acceleration = live.acceleration;
            candidate.dynamics = live.dynamics;
            candidate.physicalSupport = live.physicalSupport;
            candidate.model = live.model;
            candidate.groundProvider = live.groundProvider;
            candidate.formationSlot = slot.id;
            candidate.targets = {slot.position};
            if (routing && (!live.groundProvider || routing->provider == live.groundProvider))
                candidate.retainedRouting = std::move(routing);
            else
                routing.reset();
            const std::weak_ptr previous = candidate.retainedRouting;
            static_cast<void>(planLeg(candidate, definition, document, false));
            if (candidate.retainedRouting) {
                if (candidate.retainedRouting == previous.lock())
                    ++formationRoutingWarmQueries;
                else
                    ++formationRoutingColdQueries;
            }
            routing = candidate.retainedRouting;
            if (candidate.route.status != PathStatus::success
                && candidate.route.status != PathStatus::noPath
                && candidate.route.status != PathStatus::partial)
                return rejected(candidate.route.status, "Formation : recherche refusee");
            if (!candidate.runnable)
                continue;
            const auto settings = NavigationMotionScheduleSettings{}
                                      .step(timeStep)
                                      .steps(document.reservationRecovery.maximumSteps)
                                      .hold(document.reservationRecovery.goalHoldSeconds);
            const auto forecast = candidate.reservationSchedule(definition, settings);
            formationForecastSteps = forecast.steps;
            if (forecast.status == PathStatus::noPath)
                continue;
            if (forecast.status != PathStatus::success)
                return rejected(forecast.status, "Formation : prevision refusee");
            if (!forecast.points.empty()
                && distance(forecast.terminal.position, slot.position)
                       <= definition.controller.waypointTolerance)
                formationCosts[row * slots.size() + column] = forecast.points.back().seconds;
        }
    }
    return true;
}
} // namespace bts_editor

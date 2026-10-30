#include <rgn/engine/session/navigation_service_state.h>
#include <rgn/engine/session/service_planning.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/traffic/schedule_score.h>
#include <rgn/planning/coordination/traffic_query_policy.h>
#include <rgn/planning/core/query_interruption.h>

#include <exception>
#include <memory>
#include <new>
#include <optional>
#include <utility>
#include <vector>

#include "rgn/engine/session/navigation_service.h"
#include "rgn/motion/control/movement_controller.h"
#include "rgn/motion/control/navigation_traffic_arbitration.h"
#include "rgn/motion/trajectory/motion_plan.h"
#include "rgn/navigation/foundation/navigation_types.h"
#include "rgn/planning/core/navigation_pathing_types.h"
#include "rgn/planning/core/navigation_query_policy.h"
#include "rgn/world/geometry/trajectory_constraint.h"

namespace rgn::engine_detail {
NavigationTrafficResult
ServicePlanning::reconsiderTraffic(NavigationService& service,
                                   NavigationAgentHandle handle,
                                   const MovementState& observed,
                                   const NavigationTrafficSettings& settings,
                                   NavigationServiceRequestSettings query,
                                   const std::shared_ptr<const NavigationQueryPolicy>& traffic,
                                   const NavigationDrivenForecast* dynamics) {
    NavigationTrafficResult result;
    auto* owner = service.implementation_.get();
    auto* agent = owner ? owner->resolve(handle) : nullptr;
    if (!agent || !traffic || !observed.valid() || !settings.valid() || !query.valid()) {
        result.decision = NavigationTrafficDecision::failed;
        result.status = PathStatus::invalidRequest;
        return result;
    }
    if (agent->state != NavigationServiceState::followingPath || agent->planningCancellation
        || agent->controller.isBraking())
        return result;
    if (agent->reservationExecution || agent->observation.noLocomotion || agent->actionExecution
        || !agent->plan) {
        result.decision = NavigationTrafficDecision::unsupported;
        return result;
    }
    result.decision = NavigationTrafficDecision::failed;
    try {
        if (!owner->routeCurrent(agent->route)) {
            result.status = PathStatus::staleVolume;
            return result;
        }
        query.pathfinding.policies.generic = std::make_shared<planning_detail::TrafficQueryPolicy>(
            traffic, query.pathfinding.policies.generic);
        auto work = prepareGoal(service, handle, observed.position, agent->destination, query);
        result.status = work.route.query.status;
        if (result.status != PathStatus::success)
            return result;
        if (!work.plan) {
            result.decision = NavigationTrafficDecision::unsupported;
            return result;
        }
        if (agent->route.query.path.points.empty() || work.route.query.path.points.empty()
            || distance(agent->route.query.path.points.back().position,
                        work.route.query.path.points.back().position)
                   > agent->arrivalTolerance) {
            result.status = PathStatus::noPath;
            return result;
        }
        const bool composite = agent->plan->segmentCount() != 1 || agent->plan->departure(0)
                               || work.plan->segmentCount() != 1 || work.plan->departure(0);
        std::optional<MovementController> candidate;
        if (composite) {
            if (!dynamics || !dynamics->valid() || !dynamics->settings.actionPrediction) {
                result.decision = NavigationTrafficDecision::unsupported;
                return result;
            }
            auto replacement =
                owner->snapshotPlayback(handle, &work.route, &*work.plan, agent->request);
            if (!replacement) {
                result.decision = NavigationTrafficDecision::unsupported;
                return result;
            }
            candidate =
                snapshotMotionController(replacement->implementation_->resolve(handle)->controller);
            if (!candidate) {
                result.status = PathStatus::invalidRequest;
                return result;
            }
            const auto prediction = NavigationMotionScheduleSettings{}
                                        .step(settings.forecastTimeStep)
                                        .steps(settings.maximumForecastSteps)
                                        .hold(static_cast<double>(settings.forecastTimeStep));
            const auto score = [&](const NavigationService& playback, double& seconds) {
                result.status = query_detail::interruptionStatus(work.query.pathfinding.execution);
                if (result.status != PathStatus::success)
                    return false;
                std::vector<TrajectoryConstraintStamp> stamps;
                const auto forecast = NavigationService::Implementation::forecastDrivenPlayback(
                    playback,
                    handle,
                    *dynamics,
                    prediction,
                    &stamps,
                    work.query.pathfinding.execution);
                result.forecastSteps += forecast.schedule.steps;
                result.status = forecast.schedule.status;
                if (result.status != PathStatus::success)
                    return false;
                result.status = motion_detail::scoreTrafficSchedule(
                    {forecast.schedule.points, {}, agent->profile.maximumSpeed, {}, stamps},
                    *traffic,
                    work.query.pathfinding.execution,
                    seconds);
                return result.status == PathStatus::success;
            };
            if (!score(service, result.currentSeconds)
                || !score(*replacement, result.candidateSeconds))
                return result;
            motion_detail::decideTrafficGain(result, settings);
        } else {
            candidate.emplace(agent->profile, agent->controllerSettings);
            if (!candidate->setMotionPlan(*work.plan)) {
                result.status = work.plan->status() == MotionPlanStatus::budgetExceeded
                                    ? PathStatus::budgetExceeded
                                    : PathStatus::noPath;
                return result;
            }
            result = compareTrafficRoutes(agent->controller,
                                          *candidate,
                                          observed,
                                          *traffic,
                                          settings,
                                          work.query.pathfinding.execution,
                                          dynamics);
        }
        if (result.decision != NavigationTrafficDecision::replaced)
            return result;
        result.status = query_detail::interruptionStatus(work.query.pathfinding.execution);
        if (result.status == PathStatus::success
            && (!owner->routeCurrent(agent->route) || !owner->routeCurrent(work.route)))
            result.status = PathStatus::staleVolume;
        if (result.status != PathStatus::success) {
            result.decision = NavigationTrafficDecision::failed;
            return result;
        }
        // The Engine owner lock serializes mutations/cancellation. Commit owns no fallible copy
        // and keeps request identity, destination queue and observed momentum.
        rgn::NavigationService::Implementation::installPreparedRoute(
            *agent, std::move(*candidate), std::move(work.route), std::move(work.plan));
    } catch (const std::bad_alloc&) {
        result.decision = NavigationTrafficDecision::failed;
        result.status = PathStatus::budgetExceeded;
    } catch (const std::exception&) {
        result.decision = NavigationTrafficDecision::failed;
        result.status = PathStatus::invalidRequest;
    } catch (...) {
        result.decision = NavigationTrafficDecision::failed;
        result.status = PathStatus::invalidRequest;
    }
    return result;
}
} // namespace rgn::engine_detail

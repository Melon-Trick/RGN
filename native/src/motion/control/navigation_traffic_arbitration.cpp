#include <beyond_the_stars/motion/control/navigation_traffic_arbitration.h>
#include <beyond_the_stars/planning/core/query_interruption.h>

#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>

#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/navigation_query_policy.h"
#include "beyond_the_stars/planning/core/query_options.h"

namespace beyond_the_stars {
bool NavigationTrafficSettings::valid() const noexcept {
    return std::isfinite(intervalSeconds) && intervalSeconds > 0 && std::isfinite(cooldownSeconds)
           && cooldownSeconds >= 0 && std::isfinite(minimumGainSeconds) && minimumGainSeconds >= 0
           && std::isfinite(minimumGainRatio) && minimumGainRatio >= 0 && minimumGainRatio <= 1
           && std::isfinite(forecastTimeStep) && forecastTimeStep > 0 && maximumForecastSteps > 0
           && maximumForecastSteps <= std::numeric_limits<std::size_t>::max() - 2;
}
NavigationTrafficResult compareTrafficRoutes(const MovementController& current,
                                             const MovementController& candidate,
                                             const MovementState& observed,
                                             const NavigationQueryPolicy& traffic,
                                             const NavigationTrafficSettings& settings,
                                             const QueryControl& control) {
    NavigationTrafficResult result;
    result.decision = NavigationTrafficDecision::failed;
    result.status = PathStatus::invalidRequest;
    if (!settings.valid() || !observed.valid())
        return result;
    if (current.isBraking() || candidate.isBraking() || current.path().points.empty()
        || candidate.path().points.empty()
        || current.path().points.back().position != candidate.path().points.back().position) {
        result.decision = NavigationTrafficDecision::unsupported;
        return result;
    }
    const auto score = [&](const MovementController& controller, double& output) {
        const auto plan = controller.motionPlan();
        if (!plan || plan->segmentCount() != 1 || plan->departure(0)) {
            result.decision = NavigationTrafficDecision::unsupported;
            return false;
        }
        const auto leaf = plan->segment(0);
        const auto stamp = leaf ? leaf->constraintStamp() : std::nullopt;
        if (!stamp || controller.agent().maximumSpeed <= 0) {
            result.decision = NavigationTrafficDecision::unsupported;
            return false;
        }
        const auto prediction = NavigationMotionScheduleSettings{}
                                    .step(settings.forecastTimeStep)
                                    .steps(settings.maximumForecastSteps)
                                    .hold(static_cast<double>(settings.forecastTimeStep));
        result.status = query_detail::interruptionStatus(control);
        if (result.status != PathStatus::success)
            return false;
        const auto schedule = buildMotionSchedule(controller, observed, prediction);
        result.forecastSteps += schedule.steps;
        result.status = schedule.status;
        if (result.status != PathStatus::success || schedule.points.empty())
            return false;
        output = schedule.points.back().seconds - prediction.goalHoldSeconds;
        QueryPolicyContext context;
        context.domain = stamp->domain;
        context.source = stamp->source;
        context.revision = stamp->revision;
        context.operation = QueryPolicyOperation::traversalCost;
        for (std::size_t i = 1; i < schedule.points.size(); ++i) {
            result.status = query_detail::interruptionStatus(control);
            if (result.status != PathStatus::success)
                return false;
            context.from = schedule.points[i - 1].position;
            context.to = schedule.points[i].position;
            const float cost = traffic.evaluate(context);
            if (!std::isfinite(cost) || cost < 0) {
                result.status = PathStatus::invalidRequest;
                return false;
            }
            output +=
                static_cast<double>(cost) / static_cast<double>(controller.agent().maximumSpeed);
        }
        return std::isfinite(output);
    };
    if (!score(current, result.currentSeconds) || !score(candidate, result.candidateSeconds))
        return result;
    const double gain = result.currentSeconds - result.candidateSeconds;
    result.decision = gain > 0 && gain >= settings.minimumGainSeconds
                              && gain >= result.currentSeconds * settings.minimumGainRatio
                          ? NavigationTrafficDecision::replaced
                          : NavigationTrafficDecision::retained;
    return result;
}
} // namespace beyond_the_stars

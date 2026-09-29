#include <beyond_the_stars/motion/control/navigation_driven_motion.h>
#include <beyond_the_stars/motion/control/navigation_traffic_arbitration.h>
#include <beyond_the_stars/motion/control/traffic_schedule_score.h>
#include <beyond_the_stars/planning/core/query_interruption.h>

#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>

#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/motion/control/navigation_motion_schedule.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/navigation_query_policy.h"
#include "beyond_the_stars/planning/core/query_options.h"

namespace beyond_the_stars {
PathStatus motion_detail::scoreTrafficSchedule(const TrafficScheduleView& schedule,
                                               const NavigationQueryPolicy& traffic,
                                               const QueryControl& control,
                                               double& seconds) {
    const auto points = schedule.points;
    if (points.size() < 2 || !std::isfinite(schedule.maximumSpeed) || schedule.maximumSpeed <= 0)
        return PathStatus::invalidRequest;
    const auto stamps = schedule.stamps;
    const std::size_t extra = stamps.empty() ? 0 : points.size() - 1 - stamps.size();
    if (!stamps.empty()
        && (stamps.size() > points.size() - 1 || extra > 1
            || (extra && points[0].position != points[1].position)))
        return PathStatus::invalidRequest;
    seconds = points[points.size() - 2].seconds - points.front().seconds;
    QueryPolicyContext context;
    context.domain = schedule.stamp.domain;
    context.source = schedule.stamp.source;
    context.revision = schedule.stamp.revision;
    context.operation = QueryPolicyOperation::traversalCost;
    for (std::size_t i = 1; i < points.size(); ++i) {
        const auto status = query_detail::interruptionStatus(control);
        if (status != PathStatus::success)
            return status;
        if (!stamps.empty()) {
            const auto& stamp = stamps[i > extra ? i - 1 - extra : 0];
            if (!stamp.domain.valid())
                return PathStatus::invalidRequest;
            context.domain = stamp.domain;
            context.source = stamp.source;
            context.revision = stamp.revision;
        }
        context.from = points[i - 1].position - schedule.centerOffset;
        context.to = points[i].position - schedule.centerOffset;
        const float cost = traffic.evaluate(context);
        if (!std::isfinite(cost) || cost < 0)
            return PathStatus::invalidRequest;
        seconds += static_cast<double>(cost) / static_cast<double>(schedule.maximumSpeed);
    }
    return std::isfinite(seconds) && seconds >= 0 ? PathStatus::success
                                                  : PathStatus::invalidRequest;
}

void motion_detail::decideTrafficGain(NavigationTrafficResult& result,
                                      const NavigationTrafficSettings& settings) {
    const double gain = result.currentSeconds - result.candidateSeconds;
    result.decision = gain > 0 && gain >= settings.minimumGainSeconds
                              && gain >= result.currentSeconds * settings.minimumGainRatio
                          ? NavigationTrafficDecision::replaced
                          : NavigationTrafficDecision::retained;
}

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
                                             const QueryControl& control,
                                             const NavigationDrivenForecast* dynamics) {
    NavigationTrafficResult result;
    result.decision = NavigationTrafficDecision::failed;
    result.status = PathStatus::invalidRequest;
    if (!settings.valid() || !observed.valid() || (dynamics && !dynamics->valid()))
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
        const auto schedule = dynamics
                                  ? buildDrivenSchedule(controller,
                                                        *dynamics->model,
                                                        dynamics->settings,
                                                        dynamics->observed,
                                                        prediction,
                                                        control)
                                        .schedule
                                  : buildMotionSchedule(controller, observed, prediction, control);
        result.forecastSteps += schedule.steps;
        result.status = schedule.status;
        if (result.status != PathStatus::success || schedule.points.empty())
            return false;
        result.status = motion_detail::scoreTrafficSchedule(
            {schedule.points, *stamp, controller.agent().maximumSpeed, {}, {}},
            traffic,
            control,
            output);
        return result.status == PathStatus::success;
    };
    if (!score(current, result.currentSeconds) || !score(candidate, result.candidateSeconds))
        return result;
    motion_detail::decideTrafficGain(result, settings);
    return result;
}
NavigationTrafficResult compareTrafficForecasts(const NavigationTrafficForecast& current,
                                                const NavigationTrafficForecast& candidate,
                                                const NavigationQueryPolicy& traffic,
                                                const NavigationTrafficSettings& settings,
                                                const QueryControl& control) {
    NavigationTrafficResult result;
    result.decision = NavigationTrafficDecision::failed;
    result.status = PathStatus::invalidRequest;
    if (!settings.valid())
        return result;
    const auto validate = [&](const NavigationTrafficForecast& forecast) {
        const auto& schedule = forecast.schedule;
        result.status = query_detail::interruptionStatus(control);
        if (result.status != PathStatus::success)
            return false;
        if (schedule.steps > settings.maximumForecastSteps
            || schedule.points.size() > settings.maximumForecastSteps + 2
            || schedule.steps > std::numeric_limits<std::size_t>::max() - result.forecastSteps) {
            result.status = PathStatus::budgetExceeded;
            return false;
        }
        result.forecastSteps += schedule.steps;
        result.status = schedule.status;
        if (result.status != PathStatus::success)
            return false;
        result.status = PathStatus::invalidRequest;
        if (schedule.points.size() < 2 || forecast.stamps.size() != schedule.points.size() - 1
            || !std::isfinite(forecast.maximumSpeed) || forecast.maximumSpeed <= 0
            || !forecast.destination.finite() || !schedule.terminal.valid()
            || schedule.terminal.velocity != Vec3{} || schedule.terminal.acceleration != Vec3{}
            || schedule.points.back().position != schedule.terminal.position
            || schedule.points.back().position
                   != schedule.points[schedule.points.size() - 2].position)
            return false;
        for (std::size_t i = 0; i < schedule.points.size(); ++i) {
            const auto interrupted = query_detail::interruptionStatus(control);
            if (interrupted != PathStatus::success) {
                result.status = interrupted;
                return false;
            }
            const auto& point = schedule.points[i];
            if (!point.position.finite() || !std::isfinite(point.seconds) || point.seconds < 0
                || (i
                    && (point.seconds <= schedule.points[i - 1].seconds
                        || !forecast.stamps[i - 1].domain.valid())))
                return false;
        }
        return true;
    };
    if (!validate(current) || !validate(candidate))
        return result;
    if (current.schedule.points.front().position != candidate.schedule.points.front().position
        || current.schedule.points.front().seconds != candidate.schedule.points.front().seconds
        || current.destination != candidate.destination
        || current.maximumSpeed != candidate.maximumSpeed)
        return result;
    result.status = motion_detail::scoreTrafficSchedule(
        {current.schedule.points, {}, current.maximumSpeed, {}, current.stamps},
        traffic,
        control,
        result.currentSeconds);
    if (result.status != PathStatus::success)
        return result;
    result.status = motion_detail::scoreTrafficSchedule(
        {candidate.schedule.points, {}, candidate.maximumSpeed, {}, candidate.stamps},
        traffic,
        control,
        result.candidateSeconds);
    if (result.status == PathStatus::success)
        result.status = query_detail::interruptionStatus(control);
    if (result.status == PathStatus::success)
        motion_detail::decideTrafficGain(result, settings);
    return result;
}
} // namespace beyond_the_stars

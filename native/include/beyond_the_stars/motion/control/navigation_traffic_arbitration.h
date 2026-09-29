#pragma once
#include <beyond_the_stars/motion/control/navigation_driven_motion.h>
#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <span>

namespace beyond_the_stars {
/// Opt-in route reconsideration. Scores are physical travel seconds plus captured traffic cost
/// divided by the agent's maximum speed. Host-specific search costs still select the candidate;
/// they are not reinterpreted as seconds. Forecasts cover continuous kinematic or model-driven
/// movement.
struct NavigationTrafficSettings {
    bool enabled{configuration::defaults::runtime::traffic::enabled};
    double intervalSeconds{configuration::defaults::runtime::traffic::intervalSeconds};
    double cooldownSeconds{configuration::defaults::runtime::traffic::cooldownSeconds};
    double minimumGainSeconds{configuration::defaults::runtime::traffic::minimumGainSeconds};
    double minimumGainRatio{configuration::defaults::runtime::traffic::minimumGainRatio};
    float forecastTimeStep{configuration::defaults::runtime::traffic::forecastTimeStep};
    std::size_t maximumForecastSteps{
        configuration::defaults::runtime::traffic::maximumForecastSteps};

    NavigationTrafficSettings& automatic(bool value = true) noexcept {
        enabled = value;
        return *this;
    }
    NavigationTrafficSettings& interval(double value) noexcept {
        intervalSeconds = value;
        return *this;
    }
    NavigationTrafficSettings& cooldown(double value) noexcept {
        cooldownSeconds = value;
        return *this;
    }
    NavigationTrafficSettings& gain(double seconds, double ratio) noexcept {
        minimumGainSeconds = seconds;
        minimumGainRatio = ratio;
        return *this;
    }
    NavigationTrafficSettings& prediction(float step, std::size_t steps) noexcept {
        forecastTimeStep = step;
        maximumForecastSteps = steps;
        return *this;
    }
    [[nodiscard]] bool valid() const noexcept;
};
enum class NavigationTrafficDecision : std::uint32_t {
    deferred,
    retained,
    replaced,
    unsupported,
    failed
};
struct NavigationTrafficResult {
    NavigationTrafficDecision decision{NavigationTrafficDecision::deferred};
    PathStatus status{PathStatus::success};
    double currentSeconds{};
    double candidateSeconds{};
    std::size_t forecastSteps{};
};
/// Pure comparison: never advances either controller. Both futures use exactly the same captured
/// traffic policy. A rejected/unexecutable candidate never replaces an existing valid route.
[[nodiscard]] NavigationTrafficResult
compareTrafficRoutes(const MovementController& current,
                     const MovementController& candidate,
                     const MovementState& observed,
                     const NavigationQueryPolicy& traffic,
                     const NavigationTrafficSettings& settings,
                     const QueryControl& control = {},
                     const NavigationDrivenForecast* dynamics = nullptr);
/// Borrowed host-certified future. Each edge, including the final stationary hold, has
/// provenance. Both compared futures must come from the same physical observation/profile.
/// Destination is the requested goal, independent of the actual arrival tolerance.
struct NavigationTrafficForecast {
    const NavigationMotionSchedule& schedule;
    std::span<const TrajectoryConstraintStamp> stamps;
    float maximumSpeed{};
    Vec3 destination{};
};
/// Pure individual comparison of complete futures, including composite host actions.
/// Validates time, work quotas, common initial anchor and goal; reuses the route gain rule.
/// The host owns terrain/action certification and revalidates generations before switching.
[[nodiscard]] NavigationTrafficResult
compareTrafficForecasts(const NavigationTrafficForecast& current,
                        const NavigationTrafficForecast& candidate,
                        const NavigationQueryPolicy& traffic,
                        const NavigationTrafficSettings& settings,
                        const QueryControl& control = {});
} // namespace beyond_the_stars

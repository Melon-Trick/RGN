#pragma once
#include <beyond_the_stars/engine/agents/navigation_reservation_execution.h>
#include <beyond_the_stars/engine/configuration/route_preferences_setup.h>
#include <beyond_the_stars/engine/configuration/smoothing_setup.h>
#include <beyond_the_stars/engine/navigation_engine_settings.h>
#include <beyond_the_stars/motion/control/navigation_traffic_arbitration.h>
#include <beyond_the_stars/planning/incremental/navigation_domain_routes.h>

#include <functional>
#include <optional>
#include <utility>

namespace beyond_the_stars {
/// Callback-local values; existing engine operations own validation and publication.
class NavigationAgentSetup final {
public:
    NavigationAgentSetup& incremental(std::shared_ptr<NavigationDomainRoutes> routes) {
        retainedRouting_ = std::move(routes);
        return *this;
    }
    NavigationAgentSetup& incremental(const NavigationIncrementalSettings& settings = {},
                                      bool flow = false) {
        return incremental(std::make_shared<NavigationDomainRoutes>(settings, flow));
    }
    template <class Configure>
        requires std::invocable<Configure, NavigationIncrementalSettings&>
    NavigationAgentSetup& incremental(Configure&& configure, bool flow = false) {
        NavigationIncrementalSettings settings;
        std::invoke(std::forward<Configure>(configure), settings);
        return incremental(settings, flow);
    }
    NavigationAgentSetup& flowField(const NavigationIncrementalSettings& settings = {}) {
        return incremental(settings, true);
    }
    NavigationAgentSetup& traffic(NavigationTrafficSettings value) {
        traffic_ = value;
        return *this;
    }
    template <class Configure>
        requires std::invocable<Configure, NavigationTrafficSettings&>
    NavigationAgentSetup& traffic(Configure&& configure) {
        std::invoke(std::forward<Configure>(configure), traffic_);
        return *this;
    }
    NavigationAgentSetup& reservations(NavigationReservationExecution value) {
        reservationExecution_ = std::move(value);
        return *this;
    }
    NavigationAgentSetup& settings(NavigationAgentSettings value) {
        value_ = std::move(value);
        return *this;
    }
    /// Track host positions without movement commands or action execution.
    NavigationAgentSetup& noLocomotion(bool value = true) {
        value_.observation.noLocomotion = value;
        value_.observation.replanOnDeviation = value;
        return *this;
    }
    NavigationAgentSetup& observation(NavigationObservationSettings value) {
        value_.observation = value;
        return *this;
    }
    NavigationAgentSetup& replanOnDeviation(float distance, float intervalSeconds) {
        value_.observation.replanOnDeviation = true;
        value_.observation.maximumDeviation = distance;
        value_.observation.replanIntervalSeconds = intervalSeconds;
        return *this;
    }
    NavigationAgentSetup& replanOnDeviation(bool value) {
        value_.observation.replanOnDeviation = value;
        return *this;
    }
    NavigationAgentSetup& radius(float value) {
        value_.body.radius = value;
        return *this;
    }
    NavigationAgentSetup& height(float value) {
        value_.body.height = value;
        return *this;
    }
    NavigationAgentSetup& speed(float value) {
        value_.motion.maximumSpeed = value;
        return *this;
    }
    NavigationAgentSetup& acceleration(float value) {
        value_.motion.maximumAcceleration = value;
        return *this;
    }
    NavigationAgentSetup& deceleration(float value) {
        value_.motion.maximumDeceleration = value;
        return *this;
    }
    NavigationAgentSetup& jerk(float value) {
        value_.motion.maximumJerk = value;
        return *this;
    }
    NavigationAgentSetup& turnRate(float value) {
        value_.motion.maximumTurnRateRadians = value;
        return *this;
    }
    NavigationAgentSetup& facingOnly(bool value) {
        value_.motion.moveOnlyInFacingDirection = value;
        return *this;
    }
    NavigationAgentSetup& domains(NavigationDomainSet value) {
        value_.domains = std::move(value);
        return *this;
    }
    /// Allows volumetric flight in addition to the existing domains. Does not create world data
    /// or takeoff/landing links. Use domains() to replace or revoke permissions.
    NavigationAgentSetup& flight() {
        static_cast<void>(value_.domains.allow(navigation_domains::volume));
        return *this;
    }
    NavigationAgentSetup& actions(NavigationActionSet value) {
        value_.actions = std::move(value);
        return *this;
    }
    NavigationAgentSetup& movement(MovementControllerSettings value) {
        value_.tracking = std::move(value);
        return *this;
    }

    NavigationAgentSetup& smoothing(SmoothingSettings value) {
        value_.tracking.motionPlan.smoothing = std::move(value);
        return *this;
    }
    template <class Configure>
        requires std::invocable<Configure, SmoothingSetup&>
    NavigationAgentSetup& smoothing(Configure&& configure) {
        SmoothingSetup setup(value_.tracking.motionPlan.smoothing);
        std::invoke(std::forward<Configure>(configure), setup);
        return smoothing(setup.value_);
    }
    NavigationAgentSetup& trajectory(NavigationTrajectorySettings value) {
        value_.tracking.motionPlan.fitting = value;
        return *this;
    }
    NavigationAgentSetup& routing(RoutePreferences value) {
        value_.tracking.motionPlan.routing = value;
        return *this;
    }
    template <class Configure>
        requires std::invocable<Configure, RoutePreferencesSetup&>
    NavigationAgentSetup& routing(Configure&& configure) {
        RoutePreferencesSetup setup(value_.tracking.motionPlan.routing);
        std::invoke(std::forward<Configure>(configure), setup);
        return routing(setup.value_);
    }

private:
    friend class NavigationEngine;
    NavigationAgentSettings value_{};
    NavigationTrafficSettings traffic_;
    std::shared_ptr<NavigationDomainRoutes> retainedRouting_;
    std::optional<NavigationReservationExecution> reservationExecution_;
};
} // namespace beyond_the_stars

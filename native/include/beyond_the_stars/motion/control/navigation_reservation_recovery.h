#pragma once

#include <beyond_the_stars/motion/actions/navigation_action_prediction.h>
#include <beyond_the_stars/motion/control/navigation_driven_motion.h>
#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/motion/control/navigation_reservation_cbs_settings.h>
#include <beyond_the_stars/motion/control/navigation_reservation_execution.h>

#include <limits>
#include <span>
#include <utility>

namespace beyond_the_stars {
template <class AgentHandle>
struct NavigationReservationObservation {
    AgentHandle agent;
    MovementState observed;
    std::optional<NavigationDrivenForecast> dynamics = std::nullopt;
    /// Pure predictor for composite playback recovery; borrowed for the synchronous call.
    NavigationActionPredictor actionPrediction = nullptr;
    NavigationReservationObservation& prediction(NavigationActionPredictor value) {
        actionPrediction = std::move(value);
        return *this;
    }
    [[nodiscard]] MovementState state() const noexcept {
        return dynamics ? dynamics->observed.movementState() : observed;
    }
    [[nodiscard]] bool valid() const noexcept {
        return dynamics ? dynamics->valid() : observed.valid();
    }
};
struct NavigationReservationRecoverySettings {
    NavigationReservationAlgorithm algorithm{static_cast<NavigationReservationAlgorithm>(
        configuration::defaults::runtime::reservationRecovery::algorithm)};
    NavigationReservationCbsSettings cbsSettings;
    float timeStep{configuration::defaults::runtime::motionSchedule::timeStep};
    float trackingMargin{configuration::defaults::runtime::reservationRecovery::trackingMargin};
    std::size_t maximumSteps{configuration::defaults::runtime::motionSchedule::maximumSteps};
    double goalHoldSeconds{configuration::defaults::runtime::motionSchedule::goalHoldSeconds};
    std::size_t maximumAgents{configuration::defaults::runtime::reservationRecovery::maximumAgents};
    std::size_t maximumPoints{configuration::defaults::runtime::reservationRecovery::maximumPoints};
    bool braking{configuration::defaults::runtime::motionSchedule::braking};
    bool delayDeparture{configuration::defaults::runtime::reservationRecovery::delayDeparture};
    std::size_t maximumPriorityOrders{
        configuration::defaults::runtime::reservationRecovery::maximumPriorityOrders};

    NavigationReservationRecoverySettings& strategy(NavigationReservationAlgorithm value) noexcept {
        algorithm = value;
        return *this;
    }
    NavigationReservationRecoverySettings&
    cbs(NavigationReservationCbsSettings value = {}) noexcept {
        cbsSettings = std::move(value);
        algorithm = NavigationReservationAlgorithm::cbs;
        return *this;
    }
    NavigationReservationRecoverySettings& priority() noexcept {
        algorithm = NavigationReservationAlgorithm::priority;
        return *this;
    }

    /// Bound deterministic priority permutations for delayed departures; one keeps input order.
    NavigationReservationRecoverySettings& orders(std::size_t value) noexcept {
        maximumPriorityOrders = value;
        return *this;
    }

    /// Permit bounded, fixed-step departure scheduling when every observed body is at rest.
    NavigationReservationRecoverySettings& delay(bool value = true) noexcept {
        delayDeparture = value;
        return *this;
    }

    NavigationReservationRecoverySettings& brake(bool value = true) noexcept {
        braking = value;
        return *this;
    }

    NavigationReservationRecoverySettings& step(float value) noexcept {
        timeStep = value;
        return *this;
    }
    NavigationReservationRecoverySettings& margin(float value) noexcept {
        trackingMargin = value;
        return *this;
    }
    NavigationReservationRecoverySettings& steps(std::size_t value) noexcept {
        maximumSteps = value;
        return *this;
    }
    NavigationReservationRecoverySettings& hold(double value) noexcept {
        goalHoldSeconds = value;
        return *this;
    }
    NavigationReservationRecoverySettings& agents(std::size_t value) noexcept {
        maximumAgents = value;
        return *this;
    }
    NavigationReservationRecoverySettings& points(std::size_t value) noexcept {
        maximumPoints = value;
        return *this;
    }
    [[nodiscard]] bool valid() const noexcept;
};
/// Borrowed controller and physical observation. A null controller requests stationary holding,
/// and is accepted only for a body already at rest. Every binding must refer to the target table.
struct NavigationReservationRecoveryAgent {
    const MovementController* controller{};
    NavigationReservationExecution execution;
    MovementState observed;
    /// When present, this complete physical observation replaces observed above.
    std::optional<NavigationDrivenForecast> dynamics = std::nullopt;

    [[nodiscard]] MovementState observation() const noexcept {
        return dynamics ? dynamics->observed.movementState() : observed;
    }
    [[nodiscard]] bool canHold() const noexcept {
        return dynamics ? dynamics->canHold()
                        : observed.velocity == Vec3{} && observed.acceleration == Vec3{};
    }
};
struct NavigationReservationRecovery {
    PathStatus status{PathStatus::invalidRequest};
    NavigationReservationConflict conflict{ReservationStatus::invalidRequest};
    std::size_t failedAgent{std::numeric_limits<std::size_t>::max()};
    std::vector<NavigationMotionSchedule> schedules;
};
/// Pure host forecast, including explicit final rest/contact policy. The table certifies only
/// spherical occupancy, not terrain or action execution. canWait additionally requires the
/// observed body at rest; set false for an action that cannot pause even at zero velocity.
struct NavigationPreparedReservation {
    NavigationReservationExecution execution;
    MovementState observed;
    NavigationMotionSchedule schedule;
    bool canWait{};
};
/// Admit already computed forecasts atomically using the same bounded priority scheduler as
/// recoverMotionReservations. Consumes the forecasts, never moves bodies or advances executors.
/// Every route starts at the table clock and observed sphere centre, ends at rest and includes
/// goal dwell. Failure preserves all published reservations. Callers revalidate their terrain
/// and action contracts immediately before calling. settings.braking identifies stop forecasts;
/// it does not synthesize braking. After success apply the returned departure times to playback.
[[nodiscard]] NavigationReservationRecovery
publishMotionReservations(NavigationReservations& table,
                          std::vector<NavigationPreparedReservation> agents,
                          const NavigationReservationRecoverySettings& settings = {});

/// Preview the complete group from actual positions/velocities/accelerations, then atomically
/// replace its schedules. Untouched owners remain obstacles. The brake option simulates a
/// bounded stop; only bodies already at rest may wait when delay() is enabled. Failure preserves
/// every published reservation. Controllers are borrowed read-only: after success, consumers
/// must apply controller.braking(settings.braking), as Engine/Studio do before their next step.
/// Callers serialize world edits, table clock/publication and application of movement commands.
/// A successful group is valid only for these continuous kinematic controllers and observations;
/// insufficient stopping room still refuses admission; rerouting is a separate operation.
[[nodiscard]] NavigationReservationRecovery
recoverMotionReservations(NavigationReservations& table,
                          std::span<const NavigationReservationRecoveryAgent> agents,
                          const NavigationReservationRecoverySettings& settings = {});
} // namespace beyond_the_stars

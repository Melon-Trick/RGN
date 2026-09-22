#pragma once

#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <shared_mutex>
#include <span>
#include <vector>

namespace beyond_the_stars {
enum class ReservationStatus : std::uint32_t {
    success,
    invalidRequest,
    conflict,
    stale,
    budgetExceeded
};

/// Absolute simulation time, independent of wall-clock time. Adjacent points describe
/// constant-velocity spherical occupancy; equal positions describe waiting/goal holding.
struct NavigationTimedPoint {
    Vec3 position{};
    double seconds{};
};
struct NavigationReservationSettings {
    std::size_t maximumAgents{configuration::defaults::pathfinding::reservations::maximumAgents};
    std::size_t maximumPoints{configuration::defaults::pathfinding::reservations::maximumPoints};
    double delayStepSeconds{configuration::defaults::pathfinding::reservations::delayStepSeconds};
    std::size_t maximumDelaySteps{
        configuration::defaults::pathfinding::reservations::maximumDelaySteps};
    NavigationReservationSettings& agents(std::size_t value) noexcept {
        maximumAgents = value;
        return *this;
    }
    NavigationReservationSettings& points(std::size_t value) noexcept {
        maximumPoints = value;
        return *this;
    }
    NavigationReservationSettings& delayStep(double value) noexcept {
        delayStepSeconds = value;
        return *this;
    }
    NavigationReservationSettings& delaySteps(std::size_t value) noexcept {
        maximumDelaySteps = value;
        return *this;
    }
    [[nodiscard]] bool valid() const noexcept {
        return maximumAgents > 0 && maximumPoints >= 2 && std::isfinite(delayStepSeconds)
               && delayStepSeconds > 0
               && maximumDelaySteps < std::numeric_limits<std::size_t>::max();
    }
};
struct NavigationReservationConflict {
    ReservationStatus status{ReservationStatus::success};
    std::uint64_t otherAgent{};
    double seconds{};
};
struct NavigationReservationInfo {
    std::uint64_t revision{};
    double seconds{};
    std::size_t agents{}, points{};
};
struct NavigationReservationSchedule {
    NavigationReservationConflict conflict;
    double delaySeconds{};
    std::size_t attempts{};
    std::vector<NavigationTimedPoint> points;
};

/// Native continuous space-time reservations in one fixed world frame. Thread-safe.
/// An accepted reservation certifies separation from other accepted reservations, not
/// terrain collision or execution fidelity. Callers must reserve waits and goal dwell,
/// provide a conservative body sphere, follow the schedule and release/replan deviations.
/// A topology/frame change requires advance(newRevision, now); old tokens are stale.
class NavigationReservations final {
public:
    explicit NavigationReservations(NavigationReservationSettings settings = {});
    /// Monotonic clock/revision; a newer revision atomically invalidates all old reservations.
    [[nodiscard]] ReservationStatus advance(std::uint64_t revision, double seconds);
    /// Replaces this agent atomically on success; rejected replacements preserve its old route.
    [[nodiscard]] NavigationReservationConflict
    reserve(std::uint64_t revision,
            std::uint64_t agent,
            float radius,
            std::span<const NavigationTimedPoint> points);
    /// Read-only admission check; a concurrent writer may change admission before reserve().
    [[nodiscard]] NavigationReservationConflict
    check(std::uint64_t revision,
          std::uint64_t agent,
          float radius,
          std::span<const NavigationTimedPoint> points) const;
    [[nodiscard]] ReservationStatus release(std::uint64_t revision, std::uint64_t agent);
    [[nodiscard]] NavigationReservationInfo info() const;
    /// Prioritized scheduling of a fixed route, with bounded departure-delay search.
    /// Reserves the starting wait as well as the shifted route. Admission and commit are atomic.
    /// Budget exhaustion is not a proof that no solution exists; this is not CBS/MAPF.
    [[nodiscard]] NavigationReservationSchedule
    schedule(std::uint64_t revision,
             std::uint64_t agent,
             float radius,
             std::span<const NavigationTimedPoint> points);

private:
    struct Reservation {
        float radius{};
        std::vector<NavigationTimedPoint> points;
    };
    void
    commitLocked(std::uint64_t agent, float radius, std::span<const NavigationTimedPoint> points);
    [[nodiscard]] NavigationReservationConflict
    checkLocked(std::uint64_t revision,
                std::uint64_t agent,
                float radius,
                std::span<const NavigationTimedPoint> points) const;
    NavigationReservationSettings settings_;
    mutable std::shared_mutex mutex_;
    std::map<std::uint64_t, Reservation> reservations_;
    std::uint64_t revision_{};
    double seconds_{};
    std::size_t pointCount_{};
};
} // namespace beyond_the_stars

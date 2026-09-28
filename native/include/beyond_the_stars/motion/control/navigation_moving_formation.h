#pragma once

#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/navigation/foundation/memory/shared_budget_allocator.h>
#include <beyond_the_stars/planning/coordination/navigation_formation.h>

#include <memory>
#include <span>
#include <vector>

namespace beyond_the_stars {
/// Built-in motion families; terrain measurement and physical certification are shared.
enum class NavigationMovingFormationMode : std::uint32_t {
    rigid,
    adaptive
};
enum class NavigationMovingFormationFailure : std::uint32_t {
    none,
    invalidInput,
    unsupportedCapability,
    terrain,
    separation,
    dynamics,
    reservation,
    interrupted
};

struct NavigationMovingFormationSettings {
    NavigationFormationSettings formation;
    NavigationMovingFormationMode mode{static_cast<NavigationMovingFormationMode>(
        configuration::defaults::motion::movingFormation::mode)};
    NavigationMotionScheduleSettings schedule;
    /// Maximum lateral distance measured on each side of every guide frame.
    float maximumProbeDistance{
        configuration::defaults::motion::movingFormation::maximumProbeDistance};
    float probeResolution{configuration::defaults::motion::movingFormation::probeResolution};
    /// Contract before a restriction, and retain the column until its tail clears it.
    float lookAheadDistance{configuration::defaults::motion::movingFormation::lookAheadDistance};
    std::size_t maximumFrames{configuration::defaults::motion::movingFormation::maximumFrames};
    std::size_t maximumChecks{configuration::defaults::motion::movingFormation::maximumChecks};
    NavigationMovingFormationSettings& behavior(NavigationMovingFormationMode value) noexcept {
        mode = value;
        return *this;
    }
    NavigationMovingFormationSettings& layout(NavigationFormationSettings value) noexcept {
        formation = value;
        return *this;
    }
    NavigationMovingFormationSettings& timing(NavigationMotionScheduleSettings value) noexcept {
        schedule = value;
        return *this;
    }
    NavigationMovingFormationSettings& probe(float distance, float resolution) noexcept {
        maximumProbeDistance = distance;
        probeResolution = resolution;
        return *this;
    }
    NavigationMovingFormationSettings& anticipation(float value) noexcept {
        lookAheadDistance = value;
        return *this;
    }
    NavigationMovingFormationSettings& frames(std::size_t value) noexcept {
        maximumFrames = value;
        return *this;
    }
    NavigationMovingFormationSettings& checks(std::size_t value) noexcept {
        maximumChecks = value;
        return *this;
    }
    [[nodiscard]] bool valid() const noexcept;
};

/// Each member carries its own domain/body-specific retained oracle. For Ground, clearanceRadius
/// is the extra radius required by that oracle, not the already baked navigation body radius.
/// reservationRadius is the conservative occupancy sphere, including tracking margin.
/// This family starts from rest and permits lateral translation. Actions and driven models need
/// a separate supported executor; their trajectories must never be passed off as this family.
struct NavigationMovingFormationAgent {
    std::uint64_t id{};
    NavigationAgentProfile profile;
    MovementState observed;
    std::shared_ptr<const TrajectoryConstraint> terrain;
    float clearanceRadius{};
    float reservationRadius{};
};
struct NavigationMovingFormationFrame {
    NavigationTransform frame;
    float measuredWidth{};
    float selectedWidth{};
    NavigationFormationShape shape{NavigationFormationShape::grid};
    std::size_t columns{};
    bool narrowed{};
    double seconds{};
};
struct NavigationMovingFormationTrack {
    std::uint64_t agent{};
    float radius{};
    foundation_detail::SharedBudgetVector<NavigationTimedPoint> points;
};
struct NavigationMovingFormationResult {
    PathStatus status{PathStatus::invalidRequest};
    NavigationMovingFormationFailure failure{NavigationMovingFormationFailure::invalidInput};
    std::size_t checks{}, steps{}, legs{};
    std::uint64_t failedAgent{};
    std::size_t failedFrame{};
    NavigationReservationConflict admission;
    foundation_detail::SharedBudgetVector<NavigationMovingFormationFrame> frames;
    foundation_detail::SharedBudgetVector<NavigationMovingFormationTrack> tracks;

    explicit NavigationMovingFormationResult(const RetainedMemoryBudget* budget = nullptr)
        : frames(foundation_detail::SharedBudgetAllocator<NavigationMovingFormationFrame>{budget}),
          tracks(foundation_detail::SharedBudgetAllocator<NavigationMovingFormationTrack>{budget}) {
    }
    NavigationMovingFormationResult(const NavigationMovingFormationResult&) = default;
    NavigationMovingFormationResult(NavigationMovingFormationResult&&) noexcept = default;
    ~NavigationMovingFormationResult() = default;
    NavigationMovingFormationResult& operator=(const NavigationMovingFormationResult& other) {
        if (this != &other) {
            NavigationMovingFormationResult copy(other);
            *this = std::move(copy);
        }
        return *this;
    }
    NavigationMovingFormationResult& operator=(NavigationMovingFormationResult&& other) noexcept {
        if (this != &other) {
            status = other.status;
            failure = other.failure;
            checks = other.checks;
            steps = other.steps;
            legs = other.legs;
            failedAgent = other.failedAgent;
            failedFrame = other.failedFrame;
            admission = other.admission;
            // Storage and its ledger move together, even when replacing a default result.
            frames.swap(other.frames);
            tracks.swap(other.tracks);
        }
        return *this;
    }
};

/// Move stable input-order slot identities along the supplied guide. The first frame is also a
/// target, so starting positions need not already match the shape. Each leg is driven by the real
/// shared MovementController. Affine, collinear guide legs are coalesced; other shape/direction
/// changes end at rest before the next leg. All members have
/// the same normalized progress; individual speed/acceleration/braking/jerk and every complete
/// terrain chord are certified. Rigid mode refuses a restriction; adaptive mode reuses the shared
/// layout family to contract before it and expand after the entire tail has cleared it.
/// Guide frames must describe a continuous, action-free route on each member's support. The
/// bounded lateral measurement is conservative, not a claim of globally maximal corridor width.
/// Returns no partial tracks on failure. Execution control and checks cover the entire operation.
/// An execution memory budget admits group scratch, layout slots and forecast/result point
/// buffers before allocation. Result storage (and copies) retains its ledger after return.
/// Small controller/plan objects and storage owned by external terrain callbacks are excluded.
[[nodiscard]] NavigationMovingFormationResult
buildMovingFormation(std::span<const NavigationMovingFormationAgent> agents,
                     std::span<const NavigationTransform> guide,
                     const NavigationMovingFormationSettings& settings = {},
                     const QueryControl& execution = {});

/// Prepare then atomically replace the entire group. A refusal preserves the table. Existing
/// reservations provide continuous avoidance against untouched bodies; this operation does not
/// invent a different route around a conflict. Guide selection stays with the domain planner.
[[nodiscard]] NavigationMovingFormationResult
reserveMovingFormation(NavigationReservations& table,
                       std::uint64_t revision,
                       std::span<const NavigationMovingFormationAgent> agents,
                       std::span<const NavigationTransform> guide,
                       const NavigationMovingFormationSettings& settings = {},
                       const QueryControl& execution = {});
} // namespace beyond_the_stars

#pragma once

#include <beyond_the_stars/navigation/foundation/generational_handle.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/following/navigation_progress_monitor.h>
#include <beyond_the_stars/navigation/providers/multi_domain_planner.h>
#include <beyond_the_stars/navigation/runtime/movement_controller.h>
#include <beyond_the_stars/navigation/runtime/navigation_action_system.h>

#include <cstddef>
#include <optional>
#include <string>

namespace beyond_the_stars {

struct NavigationEngineAgentTag;
struct NavigationEngineRegionTag;
/// Stable identities owned by one NavigationEngine instance.
using NavigationEngineAgentHandle = GenerationalHandle<NavigationEngineAgentTag>;
using NavigationRegionHandle = GenerationalHandle<NavigationEngineRegionTag>;

/// Result category shared by high-level engine operations.
enum class NavigationEngineStatus {
    success,
    invalidInput,
    notFound,
    buildFailed,
    registrationFailed,
    noRoute,
    cancelled,
};

/// Registered provider region without exposing its low-level provider identifier.
struct NavigationRegionResult {
    NavigationEngineStatus status{NavigationEngineStatus::invalidInput};
    NavigationRegionHandle region;
    NavDomain domain;
    Aabb bounds{};
    std::string message;

    [[nodiscard]] explicit operator bool() const noexcept {
        return status == NavigationEngineStatus::success;
    }
};

/// Accepted or rejected high-level movement request.
struct NavigationStartResult {
    NavigationEngineStatus status{NavigationEngineStatus::invalidInput};
    NavigationMoveRequestId request{};
    PathStatus pathStatus{PathStatus::invalidRequest};
    std::string message;

    [[nodiscard]] explicit operator bool() const noexcept {
        return status == NavigationEngineStatus::success;
    }
};

/// Simplified lifecycle state presented by the facade.
enum class NavigationEngineAgentState {
    unknown,
    idle,
    awaitingPath,
    moving,
    traversing,
    succeeded,
    failed,
    cancelled,
};

/// One host update: apply movement, or execute/observe the optional semantic traversal.
struct NavigationEngineFrame {
    NavigationEngineAgentHandle agent;
    NavigationMoveRequestId request{};
    NavigationEngineAgentState state{NavigationEngineAgentState::unknown};
    MovementCommand movement{};
    NavigationProgressSnapshot progress{};
    std::optional<TransitionTraversal> traversal;
    PathStatus pathStatus{PathStatus::invalidRequest};
    Vec3 destination{};
    std::size_t segmentIndex{};
    std::size_t segmentCount{};
    std::string message;
};

/// Immutable route copy suitable for rendering, reporting and gameplay inspection.
struct NavigationRouteView {
    PathStatus status{PathStatus::invalidRequest};
    Path path;
    std::size_t segmentCount{};
    std::size_t transitionCount{};
    std::size_t highLevelExpansions{};
    std::string message;

    [[nodiscard]] explicit operator bool() const noexcept {
        return status == PathStatus::success || status == PathStatus::partial;
    }
};

/// High-level connection between facade regions.
struct NavigationConnection {
    NavigationRegionHandle from;
    NavigationRegionHandle to;
    Vec3 entry{};
    Vec3 exit{};
    NavAction action;
    float traversalCost{};
    bool bidirectional{};
    bool enabled{true};
    std::uint64_t userData{};
    NavigationTransitionConstraint constraint;

    [[nodiscard]] bool valid() const noexcept;
};

} // namespace beyond_the_stars

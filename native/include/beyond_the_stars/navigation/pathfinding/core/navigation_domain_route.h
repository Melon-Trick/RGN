#pragma once

#include <beyond_the_stars/navigation/foundation/math_constants.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace beyond_the_stars {

/// Stable registered-provider identity, transported without depending on its registry.
using NavProviderId = std::uint64_t;
/// Stable identity of an explicit transition between registered providers.
using NavTransitionId = std::uint64_t;

/// Motion model carried by the planner; the host supplies its physical execution.
enum class NavigationTransitionMotion {
    unconstrained,
    ballistic,
    guided
};

/// Shared physical envelope used by provider registration, route planning and motion execution.
struct NavigationTransitionConstraint {
    NavigationTransitionMotion motion{NavigationTransitionMotion::unconstrained};
    Vec3 entryDirection{};
    Vec3 exitDirection{};
    float directionToleranceRadians{math::pi};
    float minimumSpeed{};
    float maximumSpeed{};
    float duration{};
    Vec3 gravity{};
    std::vector<Vec3> guidePoints;
    [[nodiscard]] bool valid() const noexcept;
};

/// Inclusive path-point range owned by one provider and domain.
struct DomainSegment {
    NavProviderId provider{};
    NavDomain domain;
    std::size_t firstPathPoint{};
    std::size_t lastPathPoint{};
};

/// Resolved transition occurrence in the original route; not inferred from geometric proximity.
struct TransitionTraversal {
    NavTransitionId transition{};
    NavProviderId fromProvider{};
    NavProviderId toProvider{};
    NavAction action;
    /// Exit connector in the original path. A provider-local landing may occupy the next index
    /// at the same position when it carries distinct volume/frame metadata.
    std::size_t pathPointIndex{};
    float traversalCost{};
    std::uint64_t userData{};
    NavigationTransitionConstraint constraint{};
};

/// Unified route plus provider ranges and explicit departures, independent of planner ownership.
struct MultiDomainPathResult {
    PathResult query{};
    std::vector<DomainSegment> segments;
    std::vector<TransitionTraversal> transitions;
    std::size_t highLevelExpansions{};
    [[nodiscard]] explicit operator bool() const noexcept {
        return static_cast<bool>(query);
    }
};

} // namespace beyond_the_stars

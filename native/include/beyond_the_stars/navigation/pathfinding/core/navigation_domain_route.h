#pragma once

#include <beyond_the_stars/navigation/foundation/math_constants.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

#include <cstddef>
#include <cstdint>
#include <optional>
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

/// A selected link inside one provider. Its reference belongs to source, never to the global
/// transition registry. Exact ordered endpoints are supplied to the host action executor.
struct NavigationProviderLink {
    NavDomain domain;
    std::uint64_t source{};
    std::uint64_t reference{};
    Vec3 takeoff{};
    Vec3 landing{};
    [[nodiscard]] bool valid() const noexcept {
        return domain.valid() && source != 0 && reference != 0 && takeoff.finite()
               && landing.finite();
    }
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
    /// Present for provider-local actions. transition must then be zero; dispatch uses the domain
    /// handler, not a registry entry that happens to have the same numeric reference.
    std::optional<NavigationProviderLink> providerLink{std::nullopt};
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

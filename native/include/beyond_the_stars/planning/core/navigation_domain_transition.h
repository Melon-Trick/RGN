#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/topology/navigation_transition_portal.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>

#include <cstdint>
#include <optional>

namespace beyond_the_stars {

/// Directed connection data. Construction/validation does not mutate a provider graph.
struct NavDomainTransition {
    NavTransitionId id{};
    NavProviderId fromProvider{};
    NavProviderId toProvider{};
    Vec3 entry{};
    Vec3 exit{};
    NavAction action;
    float traversalCost{};
    bool bidirectional{};
    bool enabled{true};
    std::uint64_t userData{};
    NavigationTransitionConstraint constraint{};

    /// Optional continuous Ground aperture. Absent for point links and physical actions.
    /// Derived by native streaming; entry/exit remain its feasible graph-search representatives.
    std::optional<NavigationTransitionPortal> portal;

    [[nodiscard]] bool valid() const noexcept;
};

} // namespace beyond_the_stars

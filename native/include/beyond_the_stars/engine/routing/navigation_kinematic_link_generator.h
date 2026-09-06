#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/providers/navigation_kinematic_link_builder.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <optional>
#include <vector>

namespace beyond_the_stars {

class MultiDomainPlanner;

/// Publication outcome. IDs are committed when the outermost graph transaction commits.
struct NavigationKinematicLinkReport {
    NavigationKinematicLinkDiagnostics diagnostics;
    std::vector<NavTransitionId> links;
    PathStatus status{PathStatus::success};
};

/// Synchronous orchestration: capture volumes, build candidates, then publish one transaction.
/// The caller supplies a stable whole-arc collision oracle; unknown space is not assumed free.
/// Certification covers that snapshot's spherical collision model, not host execution or future
/// edits. This is not a fly-link requirement: volumetric adjacency remains the SVO's
/// responsibility.
class NavigationKinematicLinkGenerator final {
public:
    [[nodiscard]] static NavigationKinematicLinkReport
    generateBallistic(MultiDomainPlanner& planner,
                      const TrajectoryConstraint& collision,
                      const NavigationKinematicLinkSettings& settings = {});
    [[nodiscard]] static std::optional<NavTransitionId>
    addGuided(MultiDomainPlanner& planner,
              NavProviderId from,
              NavProviderId to,
              std::vector<Vec3> guidePoints,
              float maximumSpeed,
              NavAction action = NavAction::fromName("beyond-the-stars.guided"),
              bool bidirectional = false,
              float traversalCost = 0.0F);
};

} // namespace beyond_the_stars

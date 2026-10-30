#pragma once

#include <rgn/navigation/foundation/navigation_action.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/providers/navigation_kinematic_link_builder.h>
#include <rgn/planning/core/navigation_domain_route.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <optional>
#include <vector>

namespace rgn {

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
    /// Validates and publishes the complete authored descriptor without replacing its metadata.
    /// Uses the same snapshot/revision transaction and single sweep pass as the builder overload.
    [[nodiscard]] static std::optional<NavTransitionId>
    addGuided(MultiDomainPlanner& planner,
              NavDomainTransition transition,
              const TrajectoryConstraint& collision,
              float agentRadius);
    [[nodiscard]] static NavigationKinematicLinkReport
    generateBallistic(MultiDomainPlanner& planner,
                      const TrajectoryConstraint& collision,
                      const NavigationKinematicLinkSettings& settings = {});
    /// Validates the rail outside the graph writer lock, then publishes it transactionally.
    /// Replaced/revised providers or a changed collision stamp reject publication. Providers
    /// declaring revision zero must remain immutable or use explicit registry replacement.
    /// The caller's oracle must cover all rail segments and endpoints for the requested radius.
    [[nodiscard]] static std::optional<NavTransitionId>
    addGuided(MultiDomainPlanner& planner,
              NavProviderId from,
              NavProviderId to,
              const TrajectoryConstraint& collision,
              std::vector<Vec3> guidePoints,
              float maximumSpeed,
              float agentRadius = 0.0F,
              NavAction action = navigation_actions::guided,
              bool bidirectional = false,
              float traversalCost = 0.0F);
};

} // namespace rgn

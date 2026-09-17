#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>
#include <beyond_the_stars/planning/core/navigation_domain_transition.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <span>
#include <vector>

namespace beyond_the_stars {

class Volume;
class TrajectoryConstraint;

/// Caller-owned immutable volume snapshot and its graph identity; no graph access is required.
struct NavigationKinematicLinkSource {
    NavProviderId provider{};
    std::shared_ptr<const Volume> volume;
};

/// Search limits and physical envelope for generated special-movement links.
struct NavigationKinematicLinkSettings {
    float maximumGap{4.0F};
    float maximumHeightDifference{2.0F};
    float endpointInset{0.1F};
    float minimumLaunchSpeed{};
    float maximumLaunchSpeed{12.0F};
    float minimumFlightTime{0.1F};
    float maximumFlightTime{2.5F};
    std::size_t flightTimeSamples{32};
    std::size_t arcSamples{32};
    std::size_t maximumProviderPairs{4'096};
    std::size_t maximumLinks{1'024};
    float agentRadius{};
    Vec3 gravity{0.0F, 0.0F, -9.80665F};
    /// Configurable label on generated links, not a built-in executor or agent permission.
    NavAction jumpAction{NavAction::fromName("beyond-the-stars.jump")};
    bool bidirectional{};

    [[nodiscard]] bool valid() const noexcept;
};

/// Shared work and rejection counters, independent of graph publication.
struct NavigationKinematicLinkDiagnostics {
    std::size_t consideredPairs{};
    std::size_t rejectedGeometry{};
    std::size_t rejectedKinematics{};
    std::size_t rejectedCollision{};
    /// Collision snapshot changed during generation; no candidates are returned.
    bool staleCollision{};
    bool budgetExhausted{};
};

struct NavigationKinematicLinkCandidates {
    NavigationKinematicLinkDiagnostics diagnostics;
    std::vector<NavDomainTransition> links;
};

/// Produces transition data only. The required collision oracle must cover the entire world-space
/// arc, including the gap between endpoint volumes, using a stable snapshot. Unknown space must
/// be rejected. Swept spheres include the parabola-to-chord error; endpoint occupancy is also
/// checked against both source snapshots. This certifies the supplied collision model, not host
/// control, non-spherical bodies, a supporting floor, or future world changes.
class NavigationKinematicLinkBuilder final {
public:
    /// Checks an authored guided descriptor without modifying its metadata. Entry and exit must
    /// equal the rail endpoints; the same swept-sphere contract as buildGuided applies.
    [[nodiscard]] static bool validateGuided(const NavDomainTransition& transition,
                                             const TrajectoryConstraint& collision,
                                             float agentRadius);
    /// Deterministic candidate generation in source order, without provider graph mutation.
    [[nodiscard]] static NavigationKinematicLinkCandidates
    generateBallistic(std::span<const NavigationKinematicLinkSource> sources,
                      const TrajectoryConstraint& collision,
                      const NavigationKinematicLinkSettings& settings = {});
    /// Validates the exact piecewise-linear rail with whole-segment swept spheres. Unknown or
    /// obstructed endpoints/interiors and changed collision revisions reject the entire rail.
    /// Bidirectional rails require both directed sweeps. O(points) oracle calls, O(1) extra
    /// storage beyond the moved input. No spline interpolation, physical contact or acceleration
    /// is certified; the host must not substitute a different trajectory without revalidation.
    [[nodiscard]] static std::optional<NavDomainTransition>
    buildGuided(NavProviderId from,
                NavProviderId to,
                const TrajectoryConstraint& collision,
                std::vector<Vec3> guidePoints,
                float maximumSpeed,
                float agentRadius = 0.0F,
                NavAction action = NavAction::fromName("beyond-the-stars.guided"),
                bool bidirectional = false,
                float traversalCost = 0.0F);
};

} // namespace beyond_the_stars

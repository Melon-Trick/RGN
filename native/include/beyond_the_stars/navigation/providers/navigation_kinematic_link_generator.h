#pragma once

#include <beyond_the_stars/planning/multi_domain/multi_domain_planner.h>

namespace beyond_the_stars {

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
    NavAction jumpAction{NavAction::fromName("beyond-the-stars.jump")};
    bool bidirectional{};

    [[nodiscard]] bool valid() const noexcept;
};

/// Detailed output and rejection counters from ballistic link generation.
struct NavigationKinematicLinkReport {
    std::size_t consideredPairs{};
    std::size_t rejectedGeometry{};
    std::size_t rejectedKinematics{};
    std::size_t rejectedCollision{};
    std::vector<NavTransitionId> links;
    bool budgetExhausted{};
};

/// Builds constrained transitions such as jumps and guided traversal rails.
class NavigationKinematicLinkGenerator final {
public:
    /// Discovers collision-free ballistic links between nearby providers.
    [[nodiscard]] static NavigationKinematicLinkReport
    generateBallistic(MultiDomainPlanner& planner,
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

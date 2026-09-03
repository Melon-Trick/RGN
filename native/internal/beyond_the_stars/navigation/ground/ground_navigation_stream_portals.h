#pragma once

#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_stream_partition.h>
#include <beyond_the_stars/navigation/providers/multi_domain_planner.h>

#include <memory>
#include <span>
#include <vector>

namespace beyond_the_stars::ground::streaming_detail {

struct PortalTile {
    TileCoordinate coordinate;
    Aabb coreBounds{};
    NavProviderId providerId{};
    std::shared_ptr<const GroundNavigationProvider> provider;
};

[[nodiscard]] std::vector<NavTransitionId>
rebuildPortalTopology(MultiDomainPlanner& planner,
                      std::span<const PortalTile> tiles,
                      std::span<const NavTransitionId> previousTransitions,
                      const GroundBuildSettings& settings);

} // namespace beyond_the_stars::ground::streaming_detail

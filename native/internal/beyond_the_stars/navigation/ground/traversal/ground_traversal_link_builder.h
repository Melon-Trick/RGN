#pragma once

#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>

#include <cstddef>
#include <optional>
#include <vector>

struct dtNavMeshCreateParams;
struct rcConfig;
struct rcHeightfield;

namespace beyond_the_stars::ground {

struct TraversalLinkBuffer {
    std::vector<float> vertices;
    std::vector<float> radii;
    std::vector<unsigned short> flags;
    std::vector<unsigned char> areas;
    std::vector<unsigned char> directions;
    std::vector<unsigned int> identifiers;

    [[nodiscard]] std::size_t size() const noexcept;
    void reserve(std::size_t capacity);
    void append(const TraversalLinkBuffer& source, std::size_t index);
    void replace(std::size_t destination, const TraversalLinkBuffer& source, std::size_t index);
};

struct TraversalLinkSelection {
    TraversalLinkBuffer attached;
    std::vector<GroundDebugLink> rejected;
};

[[nodiscard]] TraversalLinkBuffer generateTraversalLinks(const rcHeightfield& heightfield,
                                                         const rcConfig& config,
                                                         const GroundBuildSettings& settings,
                                                         std::size_t maximumCandidates);

[[nodiscard]] std::optional<TraversalLinkSelection>
selectAttachedTraversalLinks(const TraversalLinkBuffer& candidates,
                             const dtNavMeshCreateParams& sourceParameters,
                             const GroundBuildSettings& settings);

} // namespace beyond_the_stars::ground

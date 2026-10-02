#pragma once

#include <rgn/navigation/ground/ground_navigation_provider.h>

#include <cstddef>
#include <optional>
#include <vector>

struct rgnGroundQueryNavMeshCreateParams;
struct rgnGroundBuildConfig;
struct rgnGroundBuildHeightfield;

namespace rgn::ground {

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

[[nodiscard]] TraversalLinkBuffer
generateTraversalLinks(const rgnGroundBuildHeightfield& heightfield,
                       const rgnGroundBuildConfig& config,
                       const GroundBuildSettings& settings,
                       std::size_t maximumCandidates);

[[nodiscard]] std::optional<TraversalLinkSelection>
selectAttachedTraversalLinks(const TraversalLinkBuffer& candidates,
                             const rgnGroundQueryNavMeshCreateParams& sourceParameters,
                             const GroundBuildSettings& settings);

} // namespace rgn::ground

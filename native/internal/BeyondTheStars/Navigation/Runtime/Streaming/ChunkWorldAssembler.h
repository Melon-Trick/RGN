#pragma once

#include <BeyondTheStars/Navigation/Foundation/NavigationTopology.h>
#include <BeyondTheStars/Navigation/Streaming/NavigationChunk.h>

#include <memory>
#include <optional>
#include <span>
#include <vector>

namespace beyond_the_stars::detail {

struct ChunkWorldAssembly {
    std::vector<std::shared_ptr<Volume>> volumes;
    std::vector<NavigationPortal> portals;
};

[[nodiscard]] std::optional<ChunkWorldAssembly> assembleChunkWorld(
    std::span<const std::shared_ptr<NavigationChunk>> chunks,
    float maximumPortalGap);

} // namespace beyond_the_stars::detail

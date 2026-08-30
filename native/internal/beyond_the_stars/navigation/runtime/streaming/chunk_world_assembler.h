#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_topology.h>
#include <beyond_the_stars/navigation/streaming/navigation_chunk.h>

#include <memory>
#include <optional>
#include <span>
#include <vector>

namespace beyond_the_stars::detail {

struct ChunkWorldAssembly {
    std::vector<std::shared_ptr<Volume>> volumes;
    std::vector<NavigationPortal> portals;
};

[[nodiscard]] std::optional<ChunkWorldAssembly>
assembleChunkWorld(std::span<const std::shared_ptr<NavigationChunk>> chunks,
                   float maximumPortalGap);

} // namespace beyond_the_stars::detail

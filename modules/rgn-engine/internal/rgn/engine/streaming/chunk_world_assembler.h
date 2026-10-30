#pragma once

#include <rgn/navigation/foundation/navigation_topology.h>
#include <rgn/world/streaming/navigation_chunk.h>

#include <memory>
#include <optional>
#include <span>
#include <vector>

namespace rgn::detail {

struct ChunkWorldAssembly {
    std::vector<std::shared_ptr<Volume>> volumes;
    std::vector<NavigationPortal> portals;
};

[[nodiscard]] std::optional<ChunkWorldAssembly>
assembleChunkWorld(std::span<const std::shared_ptr<NavigationChunk>> chunks,
                   float maximumPortalGap);

} // namespace rgn::detail

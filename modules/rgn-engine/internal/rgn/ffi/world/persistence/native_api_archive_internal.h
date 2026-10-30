#pragma once
#include <rgn/engine/persistence/navigation_world_archive.h>
#include <rgn/ffi/framework/ownership/owned_operation.h>
#include <rgn/ffi/framework/transport/copy_range.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/world/streaming/native_api_streaming_internal.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/streaming/navigation_chunk.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

struct RgnNavigationWorldArchive {
    using State = rgn::ffi_detail::RetainedValue<rgn::NavigationWorldArchive>;
    std::shared_ptr<State> value;
};
namespace rgn::ffi_detail {
inline std::optional<NavigationChunkLimits> chunkLimits(const RgnNavigationChunkLimits* in) {
    if (!validStructure(in, sizeof(*in)) || in->maximum_volumes == 0
        || in->maximum_boundary_voxels == 0 || in->maximum_adjacency_entries == 0
        || in->maximum_voxel_count == 0 || in->maximum_occupied_voxel_count == 0
        || in->maximum_volumes > std::numeric_limits<std::size_t>::max()
        || in->maximum_boundary_voxels > std::numeric_limits<std::size_t>::max()
        || in->maximum_adjacency_entries > std::numeric_limits<std::size_t>::max())
        return std::nullopt;
    return NavigationChunkLimits{static_cast<std::size_t>(in->maximum_volumes),
                                 static_cast<std::size_t>(in->maximum_boundary_voxels),
                                 static_cast<std::size_t>(in->maximum_adjacency_entries),
                                 {in->maximum_voxel_count, in->maximum_occupied_voxel_count}};
}
inline std::optional<std::vector<Int3>> coordinates(const RgnInt3* data, uint64_t count) {
    if (!validBuffer(data, count))
        return std::nullopt;
    std::vector<Int3> result;
    result.reserve(static_cast<std::size_t>(count));
    for (const auto& p : std::span(data, static_cast<std::size_t>(count))) {
        if (p.x < 0 || p.y < 0 || p.z < 0)
            return std::nullopt;
        result.push_back({p.x, p.y, p.z});
    }
    return result;
}
inline std::unique_ptr<RgnNavigationChunk> ownChunk(std::shared_ptr<NavigationChunk> chunk) {
    auto result = std::make_unique<RgnNavigationChunk>();
    result->value = std::make_shared<RgnNavigationChunk::State>(std::move(chunk));
    return result;
}
inline RgnNavigationStatus archiveAccepted(bool accepted) {
    return accepted ? RGN_NAVIGATION_SUCCESS
                    : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "archive operation rejected");
}
} // namespace rgn::ffi_detail

#include <rgn/engine/persistence/navigation_world_archive.h>
#include <rgn/ffi/framework/ownership/owned_operation.h>
#include <rgn/ffi/framework/transport/copy_range.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/world/persistence/archive_stream.h>
#include <rgn/ffi/world/persistence/native_api_archive_internal.h>
#include <rgn/native_api.h>
#include <rgn/world/streaming/navigation_chunk.h>

#include <cstddef>
#include <cstdint>
#include <istream>
#include <limits>
#include <memory>
#include <optional>
#include <ostream>
#include <string_view>
#include <utility>

using namespace rgn;
using namespace rgn::ffi_detail;
namespace {
bool validInput(const RgnNavigationReadStream* input) {
    return validStructure(input, sizeof(*input))
           && (input->read ? !input->data && !input->data_size
                           : validBuffer(input->data, input->data_size)
                                 && input->data_size <= static_cast<uint64_t>(
                                        std::numeric_limits<std::ptrdiff_t>::max()));
}
template <class Value>
RgnNavigationStatus writeArchive(const Value& value, const RgnNavigationWriteStream* output) {
    if (!validStructure(output, sizeof(*output)) || !output->write)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid output stream");
    ArchiveOutputBuffer buffer(*output);
    std::ostream stream(&buffer);
    return archiveAccepted(value.serialize(stream) && buffer.finish());
}
} // namespace
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_chunk_read(const RgnNavigationReadStream* input,
                          const RgnNavigationChunkLimits* limits,
                          RgnNavigationChunk** out) {
    if (!out)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null chunk output");
    *out = nullptr;
    auto config = chunkLimits(limits);
    if (!config || !validInput(input))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid chunk input");
    return protect([&]() -> RgnNavigationStatus {
        ArchiveInputBuffer buffer(*input);
        std::istream stream(&buffer);
        auto value = NavigationChunk::deserialize(stream, *config);
        if (!value)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid chunk archive");
        *out = ownChunk(std::make_shared<NavigationChunk>(std::move(*value))).release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_chunk_write(
    const RgnNavigationChunk* chunk, const RgnNavigationWriteStream* output) {
    return ownedOperation(
        chunk, [&](auto& value) -> RgnNavigationStatus { return writeArchive(*value, output); });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_world_archive_read(const RgnNavigationReadStream* input,
                                  const RgnNavigationWorldArchiveLimits* limits,
                                  RgnNavigationWorldArchive** out) {
    if (!out)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null archive output");
    *out = nullptr;
    if (!validStructure(limits, sizeof(*limits)) || !validInput(input)
        || limits->maximum_archive_bytes > std::numeric_limits<std::size_t>::max()
        || limits->maximum_chunks > std::numeric_limits<std::size_t>::max()
        || limits->maximum_deltas > std::numeric_limits<std::size_t>::max()
        || limits->maximum_delta_voxels > std::numeric_limits<std::size_t>::max())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid world input");
    auto chunkConfig = chunkLimits(&limits->chunk_limits);
    if (!chunkConfig)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid nested limits");
    const NavigationWorldArchiveLimits config{
        static_cast<std::size_t>(limits->maximum_archive_bytes),
        static_cast<std::size_t>(limits->maximum_chunks),
        static_cast<std::size_t>(limits->maximum_deltas),
        static_cast<std::size_t>(limits->maximum_delta_voxels),
        *chunkConfig};
    if (!config.valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid world limits");
    return protect([&]() -> RgnNavigationStatus {
        ArchiveInputBuffer buffer(*input);
        std::istream stream(&buffer);
        auto value = NavigationWorldArchive::deserialize(stream, config);
        if (!value)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid world archive");
        auto result = std::make_unique<RgnNavigationWorldArchive>();
        result->value = std::make_shared<RgnNavigationWorldArchive::State>(std::move(*value));
        *out = result.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_world_archive_write(
    const RgnNavigationWorldArchive* archive, const RgnNavigationWriteStream* output) {
    return ownedOperation(
        archive, [&](auto& value) -> RgnNavigationStatus { return writeArchive(value, output); });
}
}

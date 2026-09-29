#include <beyond_the_stars/engine/persistence/navigation_world_archive.h>
#include <beyond_the_stars/ffi/framework/ownership/owned_operation.h>
#include <beyond_the_stars/ffi/framework/transport/copy_range.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/world/persistence/archive_stream.h>
#include <beyond_the_stars/ffi/world/persistence/native_api_archive_internal.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/world/streaming/navigation_chunk.h>

#include <cstddef>
#include <cstdint>
#include <istream>
#include <limits>
#include <memory>
#include <optional>
#include <ostream>
#include <string_view>
#include <utility>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
namespace {
bool validInput(const BtsNavigationReadStream* input) {
    return validStructure(input, sizeof(*input))
           && (input->read ? !input->data && !input->data_size
                           : validBuffer(input->data, input->data_size)
                                 && input->data_size <= static_cast<uint64_t>(
                                        std::numeric_limits<std::ptrdiff_t>::max()));
}
template <class Value>
BtsNavigationStatus writeArchive(const Value& value, const BtsNavigationWriteStream* output) {
    if (!validStructure(output, sizeof(*output)) || !output->write)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid output stream");
    ArchiveOutputBuffer buffer(*output);
    std::ostream stream(&buffer);
    return archiveAccepted(value.serialize(stream) && buffer.finish());
}
} // namespace
extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_chunk_read(const BtsNavigationReadStream* input,
                          const BtsNavigationChunkLimits* limits,
                          BtsNavigationChunk** out) {
    if (!out)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null chunk output");
    *out = nullptr;
    auto config = chunkLimits(limits);
    if (!config || !validInput(input))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid chunk input");
    return protect([&]() -> BtsNavigationStatus {
        ArchiveInputBuffer buffer(*input);
        std::istream stream(&buffer);
        auto value = NavigationChunk::deserialize(stream, *config);
        if (!value)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid chunk archive");
        *out = ownChunk(std::make_shared<NavigationChunk>(std::move(*value))).release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_chunk_write(
    const BtsNavigationChunk* chunk, const BtsNavigationWriteStream* output) {
    return ownedOperation(
        chunk, [&](auto& value) -> BtsNavigationStatus { return writeArchive(*value, output); });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_world_archive_read(const BtsNavigationReadStream* input,
                                  const BtsNavigationWorldArchiveLimits* limits,
                                  BtsNavigationWorldArchive** out) {
    if (!out)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null archive output");
    *out = nullptr;
    if (!validStructure(limits, sizeof(*limits)) || !validInput(input)
        || limits->maximum_archive_bytes > std::numeric_limits<std::size_t>::max()
        || limits->maximum_chunks > std::numeric_limits<std::size_t>::max()
        || limits->maximum_deltas > std::numeric_limits<std::size_t>::max()
        || limits->maximum_delta_voxels > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid world input");
    auto chunkConfig = chunkLimits(&limits->chunk_limits);
    if (!chunkConfig)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid nested limits");
    const NavigationWorldArchiveLimits config{
        static_cast<std::size_t>(limits->maximum_archive_bytes),
        static_cast<std::size_t>(limits->maximum_chunks),
        static_cast<std::size_t>(limits->maximum_deltas),
        static_cast<std::size_t>(limits->maximum_delta_voxels),
        *chunkConfig};
    if (!config.valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid world limits");
    return protect([&]() -> BtsNavigationStatus {
        ArchiveInputBuffer buffer(*input);
        std::istream stream(&buffer);
        auto value = NavigationWorldArchive::deserialize(stream, config);
        if (!value)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid world archive");
        auto result = std::make_unique<BtsNavigationWorldArchive>();
        result->value = std::make_shared<BtsNavigationWorldArchive::State>(std::move(*value));
        *out = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_world_archive_write(
    const BtsNavigationWorldArchive* archive, const BtsNavigationWriteStream* output) {
    return ownedOperation(
        archive, [&](auto& value) -> BtsNavigationStatus { return writeArchive(value, output); });
}
}

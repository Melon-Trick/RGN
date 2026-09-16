#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/planning/core/navigation_corridor.h>

#include <span>

struct BtsNavigationCorridor {
    beyond_the_stars::NavigationCorridorSpan span;
};

namespace {

// Every bulk reader uses the same overflow-safe range contract. Validate the whole request
// before writing so callers never receive a partially copied buffer on an invalid request.
template <typename Input, typename Output, typename Convert>
BtsNavigationStatus copyRange(std::span<const Input> source,
                              uint64_t first,
                              uint64_t count,
                              Output* output,
                              Convert convert) {
    using namespace beyond_the_stars::ffi_detail;
    if (first > source.size() || count > source.size() - first || (!output && count != 0)
        || count > std::numeric_limits<std::size_t>::max() / sizeof(Output))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid corridor copy range");
    for (std::size_t index = 0; index < static_cast<std::size_t>(count); ++index)
        output[index] = convert(source[static_cast<std::size_t>(first) + index]);
    return BTS_NAVIGATION_SUCCESS;
}

} // namespace

extern "C" {

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_path_get_corridor_count(const BtsNavigationPath* path, uint64_t* output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!path || !output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid path corridor count request");
    *output = static_cast<uint64_t>(path->value.topology.size());
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_path_capture_corridor(
    const BtsNavigationPath* path, uint64_t index, BtsNavigationCorridor** output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output corridor is null");
    *output = nullptr;
    if (!path || index >= path->value.topology.size())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid path corridor index");
    const auto& span = path->value.topology[static_cast<std::size_t>(index)];
    if (!span.geometry.valid() || span.firstPathPoint > span.lastPathPoint
        || span.lastPathPoint >= path->value.points.size())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid selected corridor data");
    return protect([&]() -> BtsNavigationStatus {
        auto result = std::make_unique<BtsNavigationCorridor>();
        result->span = span;
        *output = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}

void BTS_NATIVE_CALL bts_navigation_corridor_destroy(BtsNavigationCorridor* corridor) {
    delete corridor;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_corridor_get_info(
    const BtsNavigationCorridor* corridor, BtsNavigationCorridorInfo* output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!corridor || !validStructure(output, offsetof(BtsNavigationCorridorInfo, geometry)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid corridor info request");
    const auto& view = corridor->span.geometry;
    const auto& snapshot = *view.snapshot;
    output->domain = snapshot.domain.value();
    output->source = snapshot.source;
    output->first_path_point = static_cast<uint64_t>(corridor->span.firstPathPoint);
    output->last_path_point = static_cast<uint64_t>(corridor->span.lastPathPoint);
    output->vertex_count = static_cast<uint64_t>(view.vertices().size());
    output->triangle_count = static_cast<uint64_t>(view.triangles().size());
    output->cell_count = static_cast<uint64_t>(view.cells().size());
    output->storage_bytes = static_cast<uint64_t>(snapshot.storageBytes());
    output->baked_agent_radius = snapshot.bakedAgentRadius;
    output->baked_agent_height = snapshot.bakedAgentHeight;
    output->baked_vertical_resolution = snapshot.bakedVerticalResolution;
    output->reserved = 0;
    if (hasField(output, offsetof(BtsNavigationCorridorInfo, geometry), sizeof(output->geometry)))
        output->geometry = static_cast<std::uint32_t>(snapshot.geometry);
    if (hasField(output,
                 offsetof(BtsNavigationCorridorInfo, reserved_geometry),
                 sizeof(output->reserved_geometry)))
        output->reserved_geometry = 0;
    if (hasField(output, offsetof(BtsNavigationCorridorInfo, revision), sizeof(output->revision)))
        output->revision = snapshot.revision;
    if (hasField(output,
                 offsetof(BtsNavigationCorridorInfo, reference_frame),
                 sizeof(output->reference_frame)))
        output->reference_frame = snapshot.referenceFrame;
    if (hasField(output,
                 offsetof(BtsNavigationCorridorInfo, frame_revision),
                 sizeof(output->frame_revision)))
        output->frame_revision = snapshot.frameRevision;
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_corridor_copy_vertices(
    const BtsNavigationCorridor* corridor, uint64_t first, uint64_t count, BtsVec3* output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!corridor)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "corridor is null");
    return copyRange(
        corridor->span.geometry.vertices(), first, count, output, [](const auto& value) {
            return convert(value);
        });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_corridor_copy_triangles(const BtsNavigationCorridor* corridor,
                                       uint64_t first,
                                       uint64_t count,
                                       BtsNavigationCorridorTriangle* output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!corridor)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "corridor is null");
    const auto& view = corridor->span.geometry;
    return copyRange(
        view.triangles(), first, count, output, [base = view.firstVertex()](const auto& value) {
            return BtsNavigationCorridorTriangle{{static_cast<uint64_t>(value[0] - base),
                                                  static_cast<uint64_t>(value[1] - base),
                                                  static_cast<uint64_t>(value[2] - base)}};
        });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_corridor_copy_cells(const BtsNavigationCorridor* corridor,
                                   uint64_t first,
                                   uint64_t count,
                                   BtsNavigationCorridorCell* output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!corridor)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "corridor is null");
    const auto& view = corridor->span.geometry;
    return copyRange(
        view.cells(),
        first,
        count,
        output,
        [vertex = view.firstVertex(), triangle = view.firstTriangle()](const auto& value) {
            return BtsNavigationCorridorCell{value.reference,
                                             static_cast<uint64_t>(value.firstVertex - vertex),
                                             static_cast<uint64_t>(value.boundaryVertexCount),
                                             static_cast<uint64_t>(value.vertexCount),
                                             static_cast<uint64_t>(value.firstTriangle - triangle),
                                             static_cast<uint64_t>(value.triangleCount),
                                             value.transition ? 1U : 0U,
                                             0};
        });
}

} // extern "C"

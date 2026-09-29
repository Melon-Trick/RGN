#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/native_api.h>
#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#endif

#include <beyond_the_stars/ffi/framework/transport/copy_range.h>
#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/planning/core/navigation_corridor.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string_view>

struct BtsNavigationCorridor {
    beyond_the_stars::NavigationCorridorSpan span;
};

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

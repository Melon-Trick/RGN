#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/native_api.h>
#if defined(RGN_HAS_GROUND)
    #include <rgn/navigation/ground/ground_navigation_provider.h>
#endif

#include <rgn/ffi/framework/transport/copy_range.h>
#include <rgn/ffi/queries/path_conversion.h>
#include <rgn/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/planning/core/navigation_corridor.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string_view>

struct RgnNavigationCorridor {
    rgn::NavigationCorridorSpan span;
};

extern "C" {

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_path_get_corridor_count(const RgnNavigationPath* path, uint64_t* output) {
    using namespace rgn::ffi_detail;
    if (!path || !output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid path corridor count request");
    *output = static_cast<uint64_t>(path->value.topology.size());
    return RGN_NAVIGATION_SUCCESS;
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_path_capture_corridor(
    const RgnNavigationPath* path, uint64_t index, RgnNavigationCorridor** output) {
    using namespace rgn::ffi_detail;
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "output corridor is null");
    *output = nullptr;
    if (!path || index >= path->value.topology.size())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid path corridor index");
    const auto& span = path->value.topology[static_cast<std::size_t>(index)];
    if (!span.geometry.valid() || span.firstPathPoint > span.lastPathPoint
        || span.lastPathPoint >= path->value.points.size())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid selected corridor data");
    return protect([&]() -> RgnNavigationStatus {
        auto result = std::make_unique<RgnNavigationCorridor>();
        result->span = span;
        *output = result.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}

void RGN_NATIVE_CALL rgn_navigation_corridor_destroy(RgnNavigationCorridor* corridor) {
    delete corridor;
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_corridor_get_info(
    const RgnNavigationCorridor* corridor, RgnNavigationCorridorInfo* output) {
    using namespace rgn::ffi_detail;
    if (!corridor || !validStructure(output, offsetof(RgnNavigationCorridorInfo, geometry)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid corridor info request");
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
    if (hasField(output, offsetof(RgnNavigationCorridorInfo, geometry), sizeof(output->geometry)))
        output->geometry = static_cast<std::uint32_t>(snapshot.geometry);
    if (hasField(output,
                 offsetof(RgnNavigationCorridorInfo, reserved_geometry),
                 sizeof(output->reserved_geometry)))
        output->reserved_geometry = 0;
    if (hasField(output, offsetof(RgnNavigationCorridorInfo, revision), sizeof(output->revision)))
        output->revision = snapshot.revision;
    if (hasField(output,
                 offsetof(RgnNavigationCorridorInfo, reference_frame),
                 sizeof(output->reference_frame)))
        output->reference_frame = snapshot.referenceFrame;
    if (hasField(output,
                 offsetof(RgnNavigationCorridorInfo, frame_revision),
                 sizeof(output->frame_revision)))
        output->frame_revision = snapshot.frameRevision;
    return RGN_NAVIGATION_SUCCESS;
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_corridor_copy_vertices(
    const RgnNavigationCorridor* corridor, uint64_t first, uint64_t count, RgnVec3* output) {
    using namespace rgn::ffi_detail;
    if (!corridor)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "corridor is null");
    return copyRange(
        corridor->span.geometry.vertices(), first, count, output, [](const auto& value) {
            return convert(value);
        });
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_corridor_copy_triangles(const RgnNavigationCorridor* corridor,
                                       uint64_t first,
                                       uint64_t count,
                                       RgnNavigationCorridorTriangle* output) {
    using namespace rgn::ffi_detail;
    if (!corridor)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "corridor is null");
    const auto& view = corridor->span.geometry;
    return copyRange(
        view.triangles(), first, count, output, [base = view.firstVertex()](const auto& value) {
            return RgnNavigationCorridorTriangle{{static_cast<uint64_t>(value[0] - base),
                                                  static_cast<uint64_t>(value[1] - base),
                                                  static_cast<uint64_t>(value[2] - base)}};
        });
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_corridor_copy_cells(const RgnNavigationCorridor* corridor,
                                   uint64_t first,
                                   uint64_t count,
                                   RgnNavigationCorridorCell* output) {
    using namespace rgn::ffi_detail;
    if (!corridor)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "corridor is null");
    const auto& view = corridor->span.geometry;
    return copyRange(
        view.cells(),
        first,
        count,
        output,
        [vertex = view.firstVertex(), triangle = view.firstTriangle()](const auto& value) {
            return RgnNavigationCorridorCell{value.reference,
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

#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/native_api.h>
#if defined(RGN_HAS_GROUND)
    #include <rgn/navigation/ground/ground_navigation_provider.h>
#endif
#include <rgn/engine/plugins/plugin_geometry_conversion.h>
#include <rgn/engine/world/navigation_dynamic_occlusion.h>
#include <rgn/ffi/abi/budget_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/framework/ownership/owned_operation.h>
#include <rgn/ffi/world/native_shape.h>
#include <rgn/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/volume/volume.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>
using namespace rgn;
using namespace rgn::ffi_detail;
struct RgnNavigationOcclusion {
    std::shared_ptr<RetainedValue<NavigationDynamicOcclusion>> value;
};
namespace {
RgnNavigationStatus published(bool success) {
    return success ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_NOT_READY,
                          "occlusion publication refused; previous ownership retained");
}
} // namespace
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_retained_budget_create(uint64_t maximum_bytes, RgnRetainedBudget** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null retained budget output");
    *output = nullptr;
    if (maximum_bytes > std::numeric_limits<std::size_t>::max())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "retained budget overflow");
    return protect([&] {
        *output = new RgnRetainedBudget{
            std::make_shared<RetainedMemoryBudget>(static_cast<std::size_t>(maximum_bytes))};
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_retained_budget_destroy(RgnRetainedBudget* value) {
    delete value;
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_retained_budget_info(const RgnRetainedBudget* value, RgnRetainedBudgetInfo* output) {
    if (!value || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid retained budget info");
    output->maximum_bytes = value->value->maximum();
    output->used_bytes = value->value->used();
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_occlusion_create(const RgnNavigationVolume* volume,
                                const RgnRetainedBudget* budget,
                                RgnNavigationOcclusion** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null occlusion output");
    *output = nullptr;
    if (!volume || !volume->value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid occlusion volume");
    return protect([&] {
        *output =
            new RgnNavigationOcclusion{std::make_shared<RetainedValue<NavigationDynamicOcclusion>>(
                volume->value, budget ? budget->value.get() : nullptr)};
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_occlusion_destroy(RgnNavigationOcclusion* value) {
    delete value;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_occlusion_update(RgnNavigationOcclusion* value,
                                                                    const RgnInt3* voxels,
                                                                    uint64_t count) {
    if ((count && !voxels) || count > std::numeric_limits<std::size_t>::max())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid occlusion voxels");
    return ownedOperation(value, [&](auto& owner) {
        std::vector<Int3> coordinates;
        coordinates.reserve(static_cast<std::size_t>(count));
        for (std::size_t i = 0; i < count; ++i)
            coordinates.push_back({voxels[i].x, voxels[i].y, voxels[i].z});
        return published(owner.update(coordinates));
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_occlusion_update_shape(RgnNavigationOcclusion* value,
                                      const RgnNavigationShape* shape,
                                      const RgnMotionTransform* transform,
                                      uint64_t maximum_voxel_tests) {
    const auto geometry = shapeOf(shape);
    if (!geometry || !transform || !plugin_detail::convert(*transform).valid()
        || maximum_voxel_tests == 0
        || maximum_voxel_tests > std::numeric_limits<std::size_t>::max())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid occlusion shape or raster budget");
    return ownedOperation(value, [&](auto& owner) {
        return published(owner.updateShape(*geometry,
                                           plugin_detail::convert(*transform),
                                           static_cast<std::size_t>(maximum_voxel_tests)));
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_occlusion_clear(RgnNavigationOcclusion* value) {
    return ownedOperation(value, [](auto& owner) { return published(owner.clear()); });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_occlusion_info(const RgnNavigationOcclusion* value, RgnOcclusionInfo* output) {
    if (!validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid occlusion info");
    return ownedOperation(value, [&](auto& owner) {
        output->volume_id = owner.volumeId();
        output->voxel_count = owner.voxels().size();
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_occlusion_copy_voxels(
    const RgnNavigationOcclusion* value, RgnInt3* output, uint64_t capacity, uint64_t* count) {
    if (!count || (capacity && !output))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid occlusion voxel output");
    return ownedOperation(value, [&](auto& owner) -> RgnNavigationStatus {
        const auto& voxels = owner.voxels();
        if (capacity && capacity < voxels.size())
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "occlusion voxel buffer too small");
        *count = voxels.size();
        if (capacity) {
            std::size_t i = 0;
            for (const auto coordinate : voxels)
                output[i++] = {coordinate.x, coordinate.y, coordinate.z};
        }
        return RGN_NAVIGATION_SUCCESS;
    });
}
}

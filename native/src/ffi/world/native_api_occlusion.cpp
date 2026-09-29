#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#endif
#include <beyond_the_stars/engine/plugins/plugin_geometry_conversion.h>
#include <beyond_the_stars/engine/world/navigation_dynamic_occlusion.h>
#include <beyond_the_stars/ffi/abi/budget_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/framework/ownership/owned_operation.h>
#include <beyond_the_stars/ffi/world/native_shape.h>
#include <beyond_the_stars/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>
using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
struct BtsNavigationOcclusion {
    std::shared_ptr<RetainedValue<NavigationDynamicOcclusion>> value;
};
namespace {
BtsNavigationStatus published(bool success) {
    return success ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_NOT_READY,
                          "occlusion publication refused; previous ownership retained");
}
} // namespace
extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_retained_budget_create(uint64_t maximum_bytes, BtsRetainedBudget** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null retained budget output");
    *output = nullptr;
    if (maximum_bytes > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "retained budget overflow");
    return protect([&] {
        *output = new BtsRetainedBudget{
            std::make_shared<RetainedMemoryBudget>(static_cast<std::size_t>(maximum_bytes))};
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_retained_budget_destroy(BtsRetainedBudget* value) {
    delete value;
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_retained_budget_info(const BtsRetainedBudget* value, BtsRetainedBudgetInfo* output) {
    if (!value || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid retained budget info");
    output->maximum_bytes = value->value->maximum();
    output->used_bytes = value->value->used();
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_occlusion_create(const BtsNavigationVolume* volume,
                                const BtsRetainedBudget* budget,
                                BtsNavigationOcclusion** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null occlusion output");
    *output = nullptr;
    if (!volume || !volume->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid occlusion volume");
    return protect([&] {
        *output =
            new BtsNavigationOcclusion{std::make_shared<RetainedValue<NavigationDynamicOcclusion>>(
                volume->value, budget ? budget->value.get() : nullptr)};
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_occlusion_destroy(BtsNavigationOcclusion* value) {
    delete value;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_occlusion_update(BtsNavigationOcclusion* value,
                                                                    const BtsInt3* voxels,
                                                                    uint64_t count) {
    if ((count && !voxels) || count > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid occlusion voxels");
    return ownedOperation(value, [&](auto& owner) {
        std::vector<Int3> coordinates;
        coordinates.reserve(static_cast<std::size_t>(count));
        for (std::size_t i = 0; i < count; ++i)
            coordinates.push_back({voxels[i].x, voxels[i].y, voxels[i].z});
        return published(owner.update(coordinates));
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_occlusion_update_shape(BtsNavigationOcclusion* value,
                                      const BtsNavigationShape* shape,
                                      const BtsMotionTransform* transform,
                                      uint64_t maximum_voxel_tests) {
    const auto geometry = shapeOf(shape);
    if (!geometry || !transform || !plugin_detail::convert(*transform).valid()
        || maximum_voxel_tests == 0
        || maximum_voxel_tests > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid occlusion shape or raster budget");
    return ownedOperation(value, [&](auto& owner) {
        return published(owner.updateShape(*geometry,
                                           plugin_detail::convert(*transform),
                                           static_cast<std::size_t>(maximum_voxel_tests)));
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_occlusion_clear(BtsNavigationOcclusion* value) {
    return ownedOperation(value, [](auto& owner) { return published(owner.clear()); });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_occlusion_info(const BtsNavigationOcclusion* value, BtsOcclusionInfo* output) {
    if (!validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid occlusion info");
    return ownedOperation(value, [&](auto& owner) {
        output->volume_id = owner.volumeId();
        output->voxel_count = owner.voxels().size();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_occlusion_copy_voxels(
    const BtsNavigationOcclusion* value, BtsInt3* output, uint64_t capacity, uint64_t* count) {
    if (!count || (capacity && !output))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid occlusion voxel output");
    return ownedOperation(value, [&](auto& owner) -> BtsNavigationStatus {
        const auto& voxels = owner.voxels();
        if (capacity && capacity < voxels.size())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "occlusion voxel buffer too small");
        *count = voxels.size();
        if (capacity) {
            std::size_t i = 0;
            for (const auto coordinate : voxels)
                output[i++] = {coordinate.x, coordinate.y, coordinate.z};
        }
        return BTS_NAVIGATION_SUCCESS;
    });
}
}

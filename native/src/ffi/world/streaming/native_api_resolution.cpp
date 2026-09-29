#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/streaming/navigation_resolution_system.h>
#include <beyond_the_stars/engine/world/volume_registry.h>
#include <beyond_the_stars/ffi/abi/structure_sizes.h>
#include <beyond_the_stars/ffi/framework/ownership/owned_operation.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/queries/provider_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/native_geometry.h>
#include <beyond_the_stars/ffi/world/native_volume_settings.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
struct BtsNavigationResolution {
    std::shared_ptr<RetainedValue<NavigationResolutionSystem>> value;
};
namespace {
static_assert(static_cast<unsigned>(NavigationResolutionBuildStatus::success)
              == BTS_RESOLUTION_SUCCESS);
static_assert(static_cast<unsigned>(NavigationResolutionBuildStatus::invalidRegion)
              == BTS_RESOLUTION_INVALID_REGION);
static_assert(static_cast<unsigned>(NavigationResolutionBuildStatus::overlappingRegions)
              == BTS_RESOLUTION_OVERLAPPING_REGIONS);
static_assert(static_cast<unsigned>(NavigationResolutionBuildStatus::regionBudgetExceeded)
              == BTS_RESOLUTION_REGION_BUDGET_EXCEEDED);
static_assert(static_cast<unsigned>(NavigationResolutionBuildStatus::buildFailed)
              == BTS_RESOLUTION_BUILD_FAILED);
void writeResult(BtsResolutionBuildResult& output, const NavigationResolutionBuildResult& value) {
    output = BtsResolutionBuildResult BTS_RESOLUTION_BUILD_RESULT_INIT;
    output.status = static_cast<BtsResolutionBuildStatus>(value.status);
    output.built_regions = value.builtRegions;
    const auto count = std::min(value.message.size(), sizeof(output.message) - 1);
    std::memcpy(output.message, value.message.data(), count);
}
BtsNavigationStatus retainProvider(std::shared_ptr<const Volume> volume,
                                   BtsNavigationProvider** output) {
    if (!volume)
        return fail(BTS_NAVIGATION_NOT_READY, "resolution volume not found");
    *output =
        new BtsNavigationProvider{std::make_shared<VolumeNavigationProvider>(std::move(volume))};
    return BTS_NAVIGATION_SUCCESS;
}
} // namespace
extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_resolution_create(BtsNavigationResolution** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null resolution output");
    *output = nullptr;
    return protect([&] {
        *output = new BtsNavigationResolution{
            std::make_shared<RetainedValue<NavigationResolutionSystem>>()};
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_resolution_destroy(BtsNavigationResolution* resolution) {
    delete resolution;
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_resolution_build(BtsNavigationResolution* resolution,
                                const BtsTriangle* triangles,
                                uint64_t triangle_count,
                                const BtsResolutionRegion* regions,
                                uint64_t region_count,
                                const BtsResolutionSettings* settings,
                                BtsResolutionBuildResult* output) {
    if (!validStructure(output, sizeof(*output)) || !validStructure(settings, sizeof(*settings))
        || settings->reject_overlaps > 1
        || settings->maximum_regions > std::numeric_limits<std::size_t>::max()
        || region_count > std::numeric_limits<std::size_t>::max() || (region_count && !regions))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid resolution request");
    const NavigationResolutionBuildSettings policy{
        static_cast<std::size_t>(settings->maximum_regions),
        settings->maximum_connection_gap,
        settings->reject_overlaps != 0};
    return ownedOperation(resolution, [&](auto& runtime) -> BtsNavigationStatus {
        // Admission precedes geometry/descriptor copies, just as in the native runtime.
        if (!policy.valid() || region_count == 0) {
            writeResult(
                *output,
                {NavigationResolutionBuildStatus::invalidRegion, 0, "invalid resolution build"});
            return BTS_NAVIGATION_SUCCESS;
        }
        if (region_count > policy.maximumRegions) {
            writeResult(*output,
                        {NavigationResolutionBuildStatus::regionBudgetExceeded,
                         0,
                         "resolution region budget exceeded"});
            return BTS_NAVIGATION_SUCCESS;
        }
        std::vector<NavigationResolutionRegion> values;
        values.reserve(static_cast<std::size_t>(region_count));
        for (std::size_t i = 0; i < region_count; ++i) {
            const auto& in = regions[i];
            if (!validStructure(&in, sizeof(in))
                || !validStructure(&in.volume, volumeCreateInfoSize)
                || !validVolumeExtension(in.volume) || (!in.name && in.name_length)
                || in.name_length > std::numeric_limits<std::size_t>::max())
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid resolution region record");
            values.push_back({{convert(in.volume.bounds.min), convert(in.volume.bounds.max)},
                              volumeBuildSettings(in.volume),
                              in.name_length
                                  ? std::string(in.name, static_cast<std::size_t>(in.name_length))
                                  : std::string{}});
        }
        auto geometry = convertTriangles(triangles, triangle_count);
        if (!geometry)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid resolution geometry");
        writeResult(*output, runtime.build(TriangleSoup(std::move(*geometry)), values, policy));
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_resolution_find_path(const BtsNavigationResolution* resolution,
                                    const BtsNavigationPathQuery* query,
                                    BtsNavigationPath** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null resolution path");
    *output = nullptr;
    const auto options = convertQuery(query);
    if (!options)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid resolution query");
    return ownedOperation(resolution, [&](auto& runtime) {
        return createPath(runtime.findPath(convert(query->start), convert(query->goal), *options),
                          output);
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_resolution_clear(BtsNavigationResolution* resolution) {
    return ownedOperation(resolution, [](auto& runtime) {
        runtime.clear();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_resolution_info(
    const BtsNavigationResolution* resolution, BtsResolutionInfo* output) {
    if (!validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid resolution info");
    return ownedOperation(resolution, [&](auto& runtime) {
        output->region_count = runtime.volumes().size();
        output->generation = runtime.generation();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_resolution_region(const BtsNavigationResolution* resolution,
                                 uint64_t index,
                                 BtsResolutionRegion* output,
                                 char* name,
                                 uint64_t capacity) {
    if (!validStructure(output, sizeof(*output)) || (capacity && !name))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid region output");
    return ownedOperation(resolution, [&](auto& runtime) -> BtsNavigationStatus {
        const auto regions = runtime.regions();
        if (index >= regions.size())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "region index out of range");
        const auto& value = regions[static_cast<std::size_t>(index)];
        if (capacity && capacity < value.name.size())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "region name buffer too small");
        *output = BtsResolutionRegion BTS_RESOLUTION_REGION_INIT;
        output->volume.bounds = {convert(value.bounds.min), convert(value.bounds.max)};
        output->volume.voxel_size = value.settings.voxelSize;
        output->volume.obstacle_padding = value.settings.obstaclePadding;
        output->volume.maximum_voxels = value.settings.maximumVoxelCount;
        output->volume.maximum_distance_field_voxels =
            value.settings.maximumPropagatedDistanceFieldVoxelCount;
        output->volume.maximum_propagated_distance = value.settings.maximumPropagatedDistance;
        output->name_length = value.name.size();
        if (capacity) {
            // Counted UTF-8 can contain embedded NUL; no extra terminator belongs to this buffer.
            std::copy(value.name.begin(), value.name.end(), name);
            output->name = name;
        }
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_resolution_provider(
    const BtsNavigationResolution* resolution, uint64_t index, BtsNavigationProvider** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null provider output");
    *output = nullptr;
    return ownedOperation(resolution, [&](auto& runtime) -> BtsNavigationStatus {
        const auto values = runtime.volumes();
        if (index >= values.size())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "volume index out of range");
        return retainProvider(values[static_cast<std::size_t>(index)], output);
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_resolution_provider_at(const BtsNavigationResolution* resolution,
                                      const BtsVec3* point,
                                      BtsNavigationProvider** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null provider output");
    *output = nullptr;
    if (!point || !convert(*point).finite())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid volume point");
    return ownedOperation(resolution, [&](auto& runtime) {
        return retainProvider(runtime.volumeAt(convert(*point)), output);
    });
}
}

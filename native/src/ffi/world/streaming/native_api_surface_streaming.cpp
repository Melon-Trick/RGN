#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/streaming/surface_navigation_runtime.h>
#include <beyond_the_stars/ffi/framework/ownership/owned_operation.h>
#include <beyond_the_stars/ffi/framework/ownership/retained_host_callback.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/queries/provider_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/native_geometry.h>
#include <beyond_the_stars/ffi/world/streaming/native_invoker.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/multi_domain/navigation_transition_generator.h>
#include <beyond_the_stars/world/geometry/geometry_provider.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;

struct BtsSurfaceStreaming {
    std::shared_ptr<RetainedValue<SurfaceNavigationRuntime>> value;
};
struct BtsSurfaceLoadRequest {
    std::shared_ptr<const GeometryProvider> value;
    uint64_t maximumTriangles{};
    bool invalid{};
};
namespace {
class SurfaceLoader final : private RetainedHostCallback<BtsSurfaceTileSettings> {
public:
    explicit SurfaceLoader(BtsSurfaceTileSettings settings) : RetainedHostCallback(settings) {}
    std::shared_ptr<const GeometryProvider> load() const {
        BtsSurfaceLoadRequest request{{}, settings_.build.maximum_triangles, false};
        if (settings_.load(settings_.user_data, &request) != BTS_NAVIGATION_SUCCESS
            || request.invalid)
            return {};
        return std::move(request.value);
    }
};
std::optional<NavigationTransitionGenerationSettings>
transitions(const BtsNavigationTransitionGenerationSettings& in) {
    if (!validStructure(&in, sizeof(in)) || in.reserved != 0 || in.bidirectional > 1
        || in.validate_endpoints > 1 || in.require_matching_domains > 1
        || in.maximum_provider_pairs > std::numeric_limits<std::size_t>::max()
        || in.maximum_generated_transitions > std::numeric_limits<std::size_t>::max())
        return {};
    NavigationTransitionGenerationSettings value;
    value.maximumGap = in.maximum_gap;
    value.endpointInset = in.endpoint_inset;
    value.baseTraversalCost = in.base_traversal_cost;
    value.costPerUnit = in.cost_per_unit;
    value.maximumProviderPairs = static_cast<std::size_t>(in.maximum_provider_pairs);
    value.maximumGeneratedTransitions = static_cast<std::size_t>(in.maximum_generated_transitions);
    value.action = NavAction::fromValue(in.action);
    value.bidirectional = in.bidirectional != 0;
    value.validateEndpoints = in.validate_endpoints != 0;
    value.requireMatchingDomains = in.require_matching_domains != 0;
    return value.valid() ? std::optional{value} : std::nullopt;
}
} // namespace
extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL bts_surface_streaming_invoker_velocity(
    BtsSurfaceStreaming* stream, uint64_t id, const BtsVec3* value) {
    return setInvokerVelocity(stream, id, value);
}
BtsNavigationStatus BTS_NATIVE_CALL bts_surface_streaming_residency_hint(
    BtsSurfaceStreaming* stream, uint64_t id, const BtsNavigationResidencyHint* value) {
    return setResidencyHint(stream, id, value);
}
BtsNavigationStatus BTS_NATIVE_CALL bts_surface_streaming_residency(
    BtsSurfaceStreaming* stream, const BtsNavigationResidencySettings* value) {
    return configureResidency(stream, value);
}
BtsNavigationStatus BTS_NATIVE_CALL bts_surface_streaming_create(
    const BtsSurfaceStreamingSettings* settings, BtsSurfaceStreaming** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null Surface output");
    *output = nullptr;
    if (!validStructure(settings, sizeof(*settings))
        || settings->maximum_loaded_tiles > std::numeric_limits<std::size_t>::max()
        || settings->memory_budget_bytes > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Surface settings");
    const auto policy = transitions(settings->transitions);
    if (!policy)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid transition policy");
    const SurfaceNavigationRuntimeSettings config{
        static_cast<std::size_t>(settings->maximum_loaded_tiles),
        static_cast<std::size_t>(settings->memory_budget_bytes),
        *policy};
    if (!config.valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid residency budget");
    return protect([&] {
        auto owner = std::make_unique<BtsSurfaceStreaming>();
        owner->value = std::make_shared<RetainedValue<SurfaceNavigationRuntime>>(config);
        *output = owner.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_surface_streaming_destroy(BtsSurfaceStreaming* stream) {
    delete stream;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_surface_load_complete(BtsSurfaceLoadRequest* request,
                                                              const BtsTriangle* triangles,
                                                              uint64_t count) {
    if (!request)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null Surface load request");
    if (request->invalid || request->value) {
        request->invalid = true;
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "duplicate Surface completion");
    }
    if (count > request->maximumTriangles) {
        request->invalid = true;
        return fail(BTS_NAVIGATION_BUDGET_EXCEEDED, "Surface input triangle budget exceeded");
    }
    const auto status = protect([&]() -> BtsNavigationStatus {
        auto data = convertTriangles(triangles, count);
        if (!data)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Surface geometry");
        request->value = std::make_shared<TriangleSoup>(std::move(*data));
        return BTS_NAVIGATION_SUCCESS;
    });
    request->invalid = status != BTS_NAVIGATION_SUCCESS;
    return status;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_surface_streaming_register(
    BtsSurfaceStreaming* stream, const BtsSurfaceTileSettings* settings) {
    if (!validStructure(settings, sizeof(*settings)) || !settings->load
        || !validCallbackOwnership(*settings)
        || settings->estimated_bytes > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Surface tile");
    const auto build = convertSurfaceSettings(&settings->build);
    if (!build)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Surface build policy");
    return ownedOperation(stream, [&](auto& runtime) {
        const auto loader = std::make_shared<SurfaceLoader>(*settings);
        return residencyAccepted(
            runtime.registerTile({settings->id,
                                  {convert(settings->bounds.min), convert(settings->bounds.max)},
                                  [loader] { return loader->load(); },
                                  *build,
                                  static_cast<std::size_t>(settings->estimated_bytes)}));
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_surface_streaming_unregister(BtsSurfaceStreaming* stream,
                                                                     uint64_t id) {
    return ownedOperation(stream, [&](auto& value) -> BtsNavigationStatus {
        return residencyAccepted(value.unregisterTile(id));
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_surface_streaming_add_invoker(
    BtsSurfaceStreaming* stream, const BtsNavigationStreamingInvoker* invoker, uint64_t* output) {
    return addInvoker(stream, invoker, output);
}
BtsNavigationStatus BTS_NATIVE_CALL bts_surface_streaming_update_invoker(
    BtsSurfaceStreaming* stream, const BtsNavigationStreamingInvoker* invoker) {
    return updateInvoker(stream, invoker);
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_surface_streaming_remove_invoker(BtsSurfaceStreaming* stream, uint64_t id) {
    return ownedOperation(stream, [&](auto& value) -> BtsNavigationStatus {
        return residencyAccepted(value.removeInvoker(id));
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_surface_streaming_update(BtsSurfaceStreaming* stream) {
    return ownedOperation(stream, [](auto& value) {
        return value.update() ? BTS_NAVIGATION_SUCCESS
                              : fail(BTS_NAVIGATION_BUILD_FAILED, "Surface publication failed");
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_surface_streaming_clear(BtsSurfaceStreaming* stream) {
    return ownedOperation(stream, [](auto& value) {
        value.clear();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_surface_streaming_rebuild(BtsSurfaceStreaming* stream,
                                                                  uint64_t id,
                                                                  const BtsTriangle* triangles,
                                                                  uint64_t count) {
    return ownedOperation(stream, [&](auto& value) -> BtsNavigationStatus {
        auto data = convertTriangles(triangles, count);
        if (!data)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Surface geometry");
        return value.rebuildTile(id, TriangleSoup(std::move(*data)))
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_BUILD_FAILED, "Surface rebuild rejected");
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_surface_streaming_find_path(const BtsSurfaceStreaming* stream,
                                const BtsNavigationPathQuery* query,
                                BtsNavigationPath** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null Surface path");
    *output = nullptr;
    const auto options = convertQuery(query);
    if (!options)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Surface query");
    return ownedOperation(stream, [&](auto& value) -> BtsNavigationStatus {
        return createPath(value.findPath(convert(query->start), convert(query->goal), *options),
                          output);
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_surface_streaming_project(const BtsSurfaceStreaming* stream,
                                                                  const BtsVec3* point,
                                                                  BtsSurfaceProjection* output) {
    if (!point || !convert(*point).finite() || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Surface projection");
    *output = BtsSurfaceProjection BTS_SURFACE_PROJECTION_INIT;
    return ownedOperation(stream, [&](auto& value) -> BtsNavigationStatus {
        if (const auto projection = value.project(convert(*point))) {
            output->patch = projection->patch;
            output->position = convert(projection->position);
            output->normal = convert(projection->normal);
            output->distance = projection->distance;
            output->found = 1;
        }
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_surface_streaming_tile(const BtsSurfaceStreaming* stream,
                                                               uint64_t id,
                                                               BtsNavigationProvider** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null Surface tile output");
    *output = nullptr;
    return ownedOperation(stream, [&](auto& value) -> BtsNavigationStatus {
        auto tile = value.tile(id);
        if (!tile)
            return fail(BTS_NAVIGATION_NOT_READY, "Surface tile not resident");
        *output = new BtsNavigationProvider{std::move(tile)};
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_surface_streaming_stats(const BtsSurfaceStreaming* stream,
                                                                BtsSurfaceStreamingStats* output) {
    if (!validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Surface stats");
    return ownedOperation(stream, [&](auto& value) -> BtsNavigationStatus {
        const auto stats = value.stats();
        output->registered_tiles = stats.registeredTiles;
        output->loaded_tiles = stats.loadedTiles;
        output->loaded_bytes = stats.loadedBytes;
        output->load_count = stats.loadCount;
        output->unload_count = stats.unloadCount;
        output->rebuild_count = stats.rebuildCount;
        output->failed_build_count = stats.failedBuildCount;
        return BTS_NAVIGATION_SUCCESS;
    });
}
}

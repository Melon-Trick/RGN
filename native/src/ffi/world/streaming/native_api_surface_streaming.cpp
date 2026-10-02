#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/streaming/surface_navigation_runtime.h>
#include <rgn/ffi/framework/ownership/owned_operation.h>
#include <rgn/ffi/framework/ownership/retained_host_callback.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/queries/path_conversion.h>
#include <rgn/ffi/queries/path_handle.h>     // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/queries/provider_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/native_geometry.h>
#include <rgn/ffi/world/streaming/native_invoker.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/native_api.h>
#include <rgn/planning/multi_domain/navigation_transition_generator.h>
#include <rgn/world/geometry/geometry_provider.h>
#include <rgn/world/geometry/triangle_soup.h>
#include <rgn/world/volume/volume.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

using namespace rgn;
using namespace rgn::ffi_detail;

struct RgnSurfaceStreaming {
    std::shared_ptr<RetainedValue<SurfaceNavigationRuntime>> value;
};
struct RgnSurfaceLoadRequest {
    std::shared_ptr<const GeometryProvider> value;
    uint64_t maximumTriangles{};
    bool invalid{};
};
namespace {
class SurfaceLoader final : private RetainedHostCallback<RgnSurfaceTileSettings> {
public:
    explicit SurfaceLoader(RgnSurfaceTileSettings settings) : RetainedHostCallback(settings) {}
    std::shared_ptr<const GeometryProvider> load() const {
        RgnSurfaceLoadRequest request{{}, settings_.build.maximum_triangles, false};
        if (settings_.load(settings_.user_data, &request) != RGN_NAVIGATION_SUCCESS
            || request.invalid)
            return {};
        return std::move(request.value);
    }
};
std::optional<NavigationTransitionGenerationSettings>
transitions(const RgnNavigationTransitionGenerationSettings& in) {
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
RgnNavigationStatus RGN_NATIVE_CALL rgn_surface_streaming_invoker_velocity(
    RgnSurfaceStreaming* stream, uint64_t id, const RgnVec3* value) {
    return setInvokerVelocity(stream, id, value);
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_surface_streaming_residency_hint(
    RgnSurfaceStreaming* stream, uint64_t id, const RgnNavigationResidencyHint* value) {
    return setResidencyHint(stream, id, value);
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_surface_streaming_residency(
    RgnSurfaceStreaming* stream, const RgnNavigationResidencySettings* value) {
    return configureResidency(stream, value);
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_surface_streaming_create(
    const RgnSurfaceStreamingSettings* settings, RgnSurfaceStreaming** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null Surface output");
    *output = nullptr;
    if (!validStructure(settings, sizeof(*settings))
        || settings->maximum_loaded_tiles > std::numeric_limits<std::size_t>::max()
        || settings->memory_budget_bytes > std::numeric_limits<std::size_t>::max())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid Surface settings");
    const auto policy = transitions(settings->transitions);
    if (!policy)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid transition policy");
    const SurfaceNavigationRuntimeSettings config{
        static_cast<std::size_t>(settings->maximum_loaded_tiles),
        static_cast<std::size_t>(settings->memory_budget_bytes),
        *policy};
    if (!config.valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid residency budget");
    return protect([&] {
        auto owner = std::make_unique<RgnSurfaceStreaming>();
        owner->value = std::make_shared<RetainedValue<SurfaceNavigationRuntime>>(config);
        *output = owner.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_surface_streaming_destroy(RgnSurfaceStreaming* stream) {
    delete stream;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_surface_load_complete(RgnSurfaceLoadRequest* request,
                                                              const RgnTriangle* triangles,
                                                              uint64_t count) {
    if (!request)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null Surface load request");
    if (request->invalid || request->value) {
        request->invalid = true;
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "duplicate Surface completion");
    }
    if (count > request->maximumTriangles) {
        request->invalid = true;
        return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "Surface input triangle budget exceeded");
    }
    const auto status = protect([&]() -> RgnNavigationStatus {
        auto data = convertTriangles(triangles, count);
        if (!data)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid Surface geometry");
        request->value = std::make_shared<TriangleSoup>(std::move(*data));
        return RGN_NAVIGATION_SUCCESS;
    });
    request->invalid = status != RGN_NAVIGATION_SUCCESS;
    return status;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_surface_streaming_register(
    RgnSurfaceStreaming* stream, const RgnSurfaceTileSettings* settings) {
    if (!validStructure(settings, sizeof(*settings)) || !settings->load
        || !validCallbackOwnership(*settings)
        || settings->estimated_bytes > std::numeric_limits<std::size_t>::max())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid Surface tile");
    const auto build = convertSurfaceSettings(&settings->build);
    if (!build)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid Surface build policy");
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
RgnNavigationStatus RGN_NATIVE_CALL rgn_surface_streaming_unregister(RgnSurfaceStreaming* stream,
                                                                     uint64_t id) {
    return ownedOperation(stream, [&](auto& value) -> RgnNavigationStatus {
        return residencyAccepted(value.unregisterTile(id));
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_surface_streaming_add_invoker(
    RgnSurfaceStreaming* stream, const RgnNavigationStreamingInvoker* invoker, uint64_t* output) {
    return addInvoker(stream, invoker, output);
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_surface_streaming_update_invoker(
    RgnSurfaceStreaming* stream, const RgnNavigationStreamingInvoker* invoker) {
    return updateInvoker(stream, invoker);
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_surface_streaming_remove_invoker(RgnSurfaceStreaming* stream, uint64_t id) {
    return ownedOperation(stream, [&](auto& value) -> RgnNavigationStatus {
        return residencyAccepted(value.removeInvoker(id));
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_surface_streaming_update(RgnSurfaceStreaming* stream) {
    return ownedOperation(stream, [](auto& value) {
        return value.update() ? RGN_NAVIGATION_SUCCESS
                              : fail(RGN_NAVIGATION_BUILD_FAILED, "Surface publication failed");
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_surface_streaming_clear(RgnSurfaceStreaming* stream) {
    return ownedOperation(stream, [](auto& value) {
        value.clear();
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_surface_streaming_rebuild(RgnSurfaceStreaming* stream,
                                                                  uint64_t id,
                                                                  const RgnTriangle* triangles,
                                                                  uint64_t count) {
    return ownedOperation(stream, [&](auto& value) -> RgnNavigationStatus {
        auto data = convertTriangles(triangles, count);
        if (!data)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid Surface geometry");
        return value.rebuildTile(id, TriangleSoup(std::move(*data)))
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_BUILD_FAILED, "Surface rebuild rejected");
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_surface_streaming_find_path(const RgnSurfaceStreaming* stream,
                                const RgnNavigationPathQuery* query,
                                RgnNavigationPath** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null Surface path");
    *output = nullptr;
    const auto options = convertQuery(query);
    if (!options)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid Surface query");
    return ownedOperation(stream, [&](auto& value) -> RgnNavigationStatus {
        return createPath(value.findPath(convert(query->start), convert(query->goal), *options),
                          output);
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_surface_streaming_project(const RgnSurfaceStreaming* stream,
                                                                  const RgnVec3* point,
                                                                  RgnSurfaceProjection* output) {
    if (!point || !convert(*point).finite() || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid Surface projection");
    *output = RgnSurfaceProjection RGN_SURFACE_PROJECTION_INIT;
    return ownedOperation(stream, [&](auto& value) -> RgnNavigationStatus {
        if (const auto projection = value.project(convert(*point))) {
            output->patch = projection->patch;
            output->position = convert(projection->position);
            output->normal = convert(projection->normal);
            output->distance = projection->distance;
            output->found = 1;
        }
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_surface_streaming_tile(const RgnSurfaceStreaming* stream,
                                                               uint64_t id,
                                                               RgnNavigationProvider** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null Surface tile output");
    *output = nullptr;
    return ownedOperation(stream, [&](auto& value) -> RgnNavigationStatus {
        auto tile = value.tile(id);
        if (!tile)
            return fail(RGN_NAVIGATION_NOT_READY, "Surface tile not resident");
        *output = new RgnNavigationProvider{std::move(tile)};
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_surface_streaming_stats(const RgnSurfaceStreaming* stream,
                                                                RgnSurfaceStreamingStats* output) {
    if (!validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid Surface stats");
    return ownedOperation(stream, [&](auto& value) -> RgnNavigationStatus {
        const auto stats = value.stats();
        output->registered_tiles = stats.registeredTiles;
        output->loaded_tiles = stats.loadedTiles;
        output->loaded_bytes = stats.loadedBytes;
        output->load_count = stats.loadCount;
        output->unload_count = stats.unloadCount;
        output->rebuild_count = stats.rebuildCount;
        output->failed_build_count = stats.failedBuildCount;
        return RGN_NAVIGATION_SUCCESS;
    });
}
}

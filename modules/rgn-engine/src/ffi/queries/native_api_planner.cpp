#include <rgn/engine/plugins/plugin_navigation_planner.h>
#include <rgn/engine/registry/compiled_query_pipeline.h>
#include <rgn/engine/registry/navigation_planner_registry.h>
#include <rgn/engine/registry/navigation_registry_handles.h>
#include <rgn/ffi/engine/event_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/engine/native_registry_helpers.h>
#include <rgn/ffi/framework/ownership/retained_host_callback.h>
#include <rgn/ffi/framework/transport/copy_range.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/queries/path_conversion.h>
#include <rgn/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/native_api.h>
#include <rgn/plugin_api.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

struct RgnNavigationQueryPipeline {
    std::shared_ptr<const rgn::CompiledQueryPipeline> value;
};
struct RgnNavigationPlanner {
    rgn::NavigationPlannerDescriptor value;
};
struct RgnNavigationPlannerRegistry {
    rgn::NavigationPlannerRegistry value;
};
namespace {
using namespace rgn;
using namespace rgn::ffi_detail;
NavigationPlannerHandle decode(uint64_t value) {
    return {static_cast<uint32_t>(value), static_cast<uint32_t>(value >> 32U)};
}
} // namespace
using namespace rgn;
using namespace rgn::ffi_detail;
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_pipeline_create(const RgnNavigationPlanner* planner,
                               const RgnNavigationPathQuery* query,
                               RgnNavigationQueryPipeline** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null pipeline output");
    *output = nullptr;
    if (!planner)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null pipeline planner");
    return protect([&]() -> RgnNavigationStatus {
        auto options = convertQuery(query);
        if (!options)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid pipeline query");
        auto compiled = NavigationQueryCompiler::compile(planner->value, std::move(*options));
        if (!compiled)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, compiled.message);
        auto outputOwner = std::make_unique<RgnNavigationQueryPipeline>();
        outputOwner->value = std::make_shared<CompiledQueryPipeline>(std::move(*compiled.pipeline));
        *output = outputOwner.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_pipeline_destroy(RgnNavigationQueryPipeline* pipeline) {
    delete pipeline;
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_pipeline_find_path(const RgnNavigationQueryPipeline* pipeline,
                                  const RgnNavigationVolume* volume,
                                  const RgnVec3* start,
                                  const RgnVec3* goal,
                                  RgnNavigationPath** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null pipeline path output");
    *output = nullptr;
    if (!pipeline || !pipeline->value || !volume || !volume->value || !start || !goal
        || !convert(*start).finite() || !convert(*goal).finite())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid pipeline execution");
    return protect([&]() -> RgnNavigationStatus {
        const auto owner = pipeline->value;
        const auto world = volume->value;
        return createPath(owner->execute(*world, convert(*start), convert(*goal)), output);
    });
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_planner_builtin(
    RgnNavigationSearchAlgorithm algorithm, RgnNavigationPlanner** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null planner output");
    *output = nullptr;
    auto selected = convertAlgorithm(algorithm);
    if (!selected)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid planner algorithm");
    return protect([&]() -> RgnNavigationStatus {
        *output = new RgnNavigationPlanner{makeVolumePlannerDescriptor(*selected)};
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_planner_create(
    const RgnNavigationPlannerSettings* settings, RgnNavigationPlanner** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null planner output");
    *output = nullptr;
    if (!validStructure(settings, sizeof(*settings)) || !settings->descriptor
        || !validCallbackOwnership(*settings)
        || !validStructure(settings->descriptor,
                           offsetof(RgnPluginPlannerDescriptor, plan)
                               + sizeof(settings->descriptor->plan))
        || (settings->descriptor->user_data && !settings->retain))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid planner settings or ownership");
    return protect([&]() -> RgnNavigationStatus {
        auto lifetime =
            std::make_shared<RetainedHostCallback<RgnNavigationPlannerSettings>>(*settings);
        auto value = plugin_detail::makePlanner(*settings->descriptor, std::move(lifetime));
        if (!value)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid planner descriptor");
        *output = new RgnNavigationPlanner{std::move(*value)};
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_planner_destroy(RgnNavigationPlanner* planner) {
    delete planner;
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_planner_find_path(const RgnNavigationPlanner* planner,
                                 const RgnNavigationVolume* volume,
                                 const RgnNavigationPathQuery* query,
                                 RgnNavigationPath** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null path output");
    *output = nullptr;
    if (!planner || !volume || !volume->value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid planner or volume");
    return protect([&]() -> RgnNavigationStatus {
        auto options = convertQuery(query);
        if (!options)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid planner query");
        // Host callbacks may close the originating handles. Retain both inputs first.
        const auto owner = planner->value;
        const auto world = volume->value;
        if (owner.builtInAlgorithm)
            options->search.algorithm = *owner.builtInAlgorithm;
        return createPath(
            owner.execute(
                owner.context, *world, convert(query->start), convert(query->goal), *options),
            output);
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_planner_get_algorithm(
    const RgnNavigationPlanner* planner, RgnNavigationSearchAlgorithm* algorithm) {
    if (!planner || !algorithm)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid algorithm output");
    *algorithm =
        planner->value.builtInAlgorithm
            ? static_cast<RgnNavigationSearchAlgorithm>(*planner->value.builtInAlgorithm) + 1
            : 0;
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_planner_copy_name(
    const RgnNavigationPlanner* planner, char* output, size_t capacity, size_t* count) {
    if (!planner || !count || (!output && capacity))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid planner name output");
    return copyText(planner->value.name, output, capacity, count);
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_planner_registry_create(RgnNavigationPlannerRegistry** output) {
    return createRegistry(output);
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_planner_registry_create_with_events(
    const RgnNavigationEventStream* events, RgnNavigationPlannerRegistry** output) {
    return createRegistry(output, NavigationPlannerRegistry(events ? events->value : nullptr));
}
void RGN_NATIVE_CALL
rgn_navigation_planner_registry_destroy(RgnNavigationPlannerRegistry* registry) {
    delete registry;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_planner_registry_register(
    RgnNavigationPlannerRegistry* registry, const RgnNavigationPlanner* planner, uint64_t* handle) {
    if (!registry || !planner || !handle)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid planner registration");
    *handle = 0;
    return protect([&]() -> RgnNavigationStatus {
        auto result = registry->value.registerPlanner(planner->value);
        if (!result)
            return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "planner registry exhausted");
        *handle = (static_cast<uint64_t>(result->generation()) << 32U) | result->index();
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_planner_registry_unregister(
    RgnNavigationPlannerRegistry* registry, uint64_t handle) {
    if (!registry)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null planner registry");
    return protect([&]() -> RgnNavigationStatus {
        return registry->value.unregisterPlanner(decode(handle)) ? RGN_NAVIGATION_SUCCESS
                                                                 : RGN_NAVIGATION_NOT_READY;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_planner_registry_resolve(
    const RgnNavigationPlannerRegistry* registry, uint64_t handle, RgnNavigationPlanner** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null planner output");
    *output = nullptr;
    if (!registry)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null planner registry");
    return protect([&]() -> RgnNavigationStatus {
        auto result = registry->value.resolve(decode(handle));
        if (!result)
            return RGN_NAVIGATION_NOT_READY;
        *output = new RgnNavigationPlanner{std::move(*result)};
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_planner_registry_contains(
    const RgnNavigationPlannerRegistry* registry, uint64_t handle, uint32_t* found) {
    if (!registry || !found)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid registry lookup");
    return protect([&]() -> RgnNavigationStatus {
        *found = registry->value.contains(decode(handle)) ? 1 : 0;
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_planner_registry_get_count(
    const RgnNavigationPlannerRegistry* registry, uint64_t* count) {
    if (!registry || !count)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid registry count");
    return protect([&]() -> RgnNavigationStatus {
        *count = registry->value.size();
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_planner_registry_clear(RgnNavigationPlannerRegistry* registry) {
    return clearRegistry(registry);
}
}

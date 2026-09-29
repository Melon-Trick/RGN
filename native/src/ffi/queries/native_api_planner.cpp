#include <beyond_the_stars/engine/plugins/plugin_navigation_planner.h>
#include <beyond_the_stars/engine/registry/compiled_query_pipeline.h>
#include <beyond_the_stars/engine/registry/navigation_planner_registry.h>
#include <beyond_the_stars/engine/registry/navigation_registry_handles.h>
#include <beyond_the_stars/ffi/engine/event_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/engine/native_registry_helpers.h>
#include <beyond_the_stars/ffi/framework/ownership/retained_host_callback.h>
#include <beyond_the_stars/ffi/framework/transport/copy_range.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/plugin_api.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

struct BtsNavigationQueryPipeline {
    std::shared_ptr<const beyond_the_stars::CompiledQueryPipeline> value;
};
struct BtsNavigationPlanner {
    beyond_the_stars::NavigationPlannerDescriptor value;
};
struct BtsNavigationPlannerRegistry {
    beyond_the_stars::NavigationPlannerRegistry value;
};
namespace {
using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
NavigationPlannerHandle decode(uint64_t value) {
    return {static_cast<uint32_t>(value), static_cast<uint32_t>(value >> 32U)};
}
} // namespace
using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_pipeline_create(const BtsNavigationPlanner* planner,
                               const BtsNavigationPathQuery* query,
                               BtsNavigationQueryPipeline** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null pipeline output");
    *output = nullptr;
    if (!planner)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null pipeline planner");
    return protect([&]() -> BtsNavigationStatus {
        auto options = convertQuery(query);
        if (!options)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid pipeline query");
        auto compiled = NavigationQueryCompiler::compile(planner->value, std::move(*options));
        if (!compiled)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, compiled.message);
        auto outputOwner = std::make_unique<BtsNavigationQueryPipeline>();
        outputOwner->value = std::make_shared<CompiledQueryPipeline>(std::move(*compiled.pipeline));
        *output = outputOwner.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_pipeline_destroy(BtsNavigationQueryPipeline* pipeline) {
    delete pipeline;
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_pipeline_find_path(const BtsNavigationQueryPipeline* pipeline,
                                  const BtsNavigationVolume* volume,
                                  const BtsVec3* start,
                                  const BtsVec3* goal,
                                  BtsNavigationPath** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null pipeline path output");
    *output = nullptr;
    if (!pipeline || !pipeline->value || !volume || !volume->value || !start || !goal
        || !convert(*start).finite() || !convert(*goal).finite())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid pipeline execution");
    return protect([&]() -> BtsNavigationStatus {
        const auto owner = pipeline->value;
        const auto world = volume->value;
        return createPath(owner->execute(*world, convert(*start), convert(*goal)), output);
    });
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_planner_builtin(
    BtsNavigationSearchAlgorithm algorithm, BtsNavigationPlanner** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null planner output");
    *output = nullptr;
    auto selected = convertAlgorithm(algorithm);
    if (!selected)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid planner algorithm");
    return protect([&]() -> BtsNavigationStatus {
        *output = new BtsNavigationPlanner{makeVolumePlannerDescriptor(*selected)};
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_planner_create(
    const BtsNavigationPlannerSettings* settings, BtsNavigationPlanner** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null planner output");
    *output = nullptr;
    if (!validStructure(settings, sizeof(*settings)) || !settings->descriptor
        || !validCallbackOwnership(*settings)
        || !validStructure(settings->descriptor,
                           offsetof(BtsPluginPlannerDescriptor, plan)
                               + sizeof(settings->descriptor->plan))
        || (settings->descriptor->user_data && !settings->retain))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid planner settings or ownership");
    return protect([&]() -> BtsNavigationStatus {
        auto lifetime =
            std::make_shared<RetainedHostCallback<BtsNavigationPlannerSettings>>(*settings);
        auto value = plugin_detail::makePlanner(*settings->descriptor, std::move(lifetime));
        if (!value)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid planner descriptor");
        *output = new BtsNavigationPlanner{std::move(*value)};
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_planner_destroy(BtsNavigationPlanner* planner) {
    delete planner;
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_planner_find_path(const BtsNavigationPlanner* planner,
                                 const BtsNavigationVolume* volume,
                                 const BtsNavigationPathQuery* query,
                                 BtsNavigationPath** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null path output");
    *output = nullptr;
    if (!planner || !volume || !volume->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid planner or volume");
    return protect([&]() -> BtsNavigationStatus {
        auto options = convertQuery(query);
        if (!options)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid planner query");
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
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_planner_get_algorithm(
    const BtsNavigationPlanner* planner, BtsNavigationSearchAlgorithm* algorithm) {
    if (!planner || !algorithm)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid algorithm output");
    *algorithm =
        planner->value.builtInAlgorithm
            ? static_cast<BtsNavigationSearchAlgorithm>(*planner->value.builtInAlgorithm) + 1
            : 0;
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_planner_copy_name(
    const BtsNavigationPlanner* planner, char* output, size_t capacity, size_t* count) {
    if (!planner || !count || (!output && capacity))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid planner name output");
    return copyText(planner->value.name, output, capacity, count);
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_planner_registry_create(BtsNavigationPlannerRegistry** output) {
    return createRegistry(output);
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_planner_registry_create_with_events(
    const BtsNavigationEventStream* events, BtsNavigationPlannerRegistry** output) {
    return createRegistry(output, NavigationPlannerRegistry(events ? events->value : nullptr));
}
void BTS_NATIVE_CALL
bts_navigation_planner_registry_destroy(BtsNavigationPlannerRegistry* registry) {
    delete registry;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_planner_registry_register(
    BtsNavigationPlannerRegistry* registry, const BtsNavigationPlanner* planner, uint64_t* handle) {
    if (!registry || !planner || !handle)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid planner registration");
    *handle = 0;
    return protect([&]() -> BtsNavigationStatus {
        auto result = registry->value.registerPlanner(planner->value);
        if (!result)
            return fail(BTS_NAVIGATION_BUDGET_EXCEEDED, "planner registry exhausted");
        *handle = (static_cast<uint64_t>(result->generation()) << 32U) | result->index();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_planner_registry_unregister(
    BtsNavigationPlannerRegistry* registry, uint64_t handle) {
    if (!registry)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null planner registry");
    return protect([&]() -> BtsNavigationStatus {
        return registry->value.unregisterPlanner(decode(handle)) ? BTS_NAVIGATION_SUCCESS
                                                                 : BTS_NAVIGATION_NOT_READY;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_planner_registry_resolve(
    const BtsNavigationPlannerRegistry* registry, uint64_t handle, BtsNavigationPlanner** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null planner output");
    *output = nullptr;
    if (!registry)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null planner registry");
    return protect([&]() -> BtsNavigationStatus {
        auto result = registry->value.resolve(decode(handle));
        if (!result)
            return BTS_NAVIGATION_NOT_READY;
        *output = new BtsNavigationPlanner{std::move(*result)};
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_planner_registry_contains(
    const BtsNavigationPlannerRegistry* registry, uint64_t handle, uint32_t* found) {
    if (!registry || !found)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid registry lookup");
    return protect([&]() -> BtsNavigationStatus {
        *found = registry->value.contains(decode(handle)) ? 1 : 0;
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_planner_registry_get_count(
    const BtsNavigationPlannerRegistry* registry, uint64_t* count) {
    if (!registry || !count)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid registry count");
    return protect([&]() -> BtsNavigationStatus {
        *count = registry->value.size();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_planner_registry_clear(BtsNavigationPlannerRegistry* registry) {
    return clearRegistry(registry);
}
}

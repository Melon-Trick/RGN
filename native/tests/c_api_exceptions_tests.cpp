
#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/engine/world/navigation_dynamic_occlusion.h>
#include <beyond_the_stars/engine/world/volume_registry.h>
#include <beyond_the_stars/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "allocation_failure.h"

namespace {
using namespace beyond_the_stars;

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

class Provider final : public INavigationProvider {
public:
    bool fail{};
    NavDomain domain() const noexcept override {
        return navigation_domains::ground;
    }
    bool valid() const noexcept override {
        return true;
    }
    Aabb bounds() const noexcept override {
        return {{0, 0, 0}, {10, 10, 10}};
    }
    PathResult findPath(Vec3 start, Vec3 goal, const QueryOptions&) const override {
        if (fail)
            return {PathStatus::noPath, {}, std::string(256, 'x')};
        Path path;
        path.points = {{start}, {goal}};
        path.length = distance(start, goal);
        path.cost = path.length;
        return {PathStatus::success, std::move(path), {}};
    }
};

template <typename Call>
bool refusesInsideAbi(Call&& call, const char* message) {
    BtsNavigationStatus status = BTS_NAVIGATION_SUCCESS;
    bool escaped = false;
    allocation_failure::arm(0);
    try {
        status = call();
    } catch (...) {
        escaped = true;
    }
    const bool injected = allocation_failure::disarm();
    return require(injected && !escaped && status == BTS_NAVIGATION_OUT_OF_MEMORY, message);
}

template <typename Call>
bool succeedsWithoutAllocation(Call&& call, const char* message) {
    allocation_failure::arm(0);
    const auto status = call();
    const bool allocated = allocation_failure::disarm();
    return require(!allocated && status == BTS_NAVIGATION_SUCCESS, message);
}

bool invalidationReachesEveryAgent() {
    BtsNavigationEngine engine{std::make_unique<NavigationEngine>()};
    const auto region = engine.value->registerProvider(std::make_shared<Provider>());
    if (!region)
        return false;
    const std::array<Vec3, 4> starts{{{1, 1, 1}, {1, 1.5F, 1}, {1, 6, 1}, {1, 1, 1}}};
    std::array<NavigationEngineAgentHandle, 4> agents;
    for (std::size_t index = 0; index < agents.size(); ++index) {
        const auto agent = engine.value->createAgent();
        if (!agent || !engine.value->navigate(*agent, starts[index], starts[index] + Vec3{8, 0, 0}))
            return false;
        agents[index] = *agent;
    }
    static_cast<void>(engine.value->cancel(agents.back()));
    const auto untouchedRequest = engine.value->status(agents[2]).request;
    const BtsAabb changed{{4, 0, 0}, {6, 2, 2}};
    bool ok = succeedsWithoutAllocation(
        [&] { return bts_navigation_engine_notify_changed(&engine, &changed); },
        "world invalidation must inspect all routes without allocating");
    for (std::size_t index = 0; index < agents.size(); ++index) {
        MovementState observed;
        observed.position = starts[index];
        const auto frame = engine.value->update(agents[index], observed, 0.05F);
        if (index < 2)
            ok &= require(frame.state == NavigationEngineAgentState::awaitingPath
                              && !frame.movement.valid,
                          "every affected agent must stop following until its route is replanned");
        else if (index == 2)
            ok &= require(frame.state == NavigationEngineAgentState::moving
                              && frame.request == untouchedRequest,
                          "a disjoint route must not be reset by invalidation");
        else
            ok &= require(frame.state == NavigationEngineAgentState::cancelled,
                          "invalidation must not restart a cancelled destination");
    }
    return ok
           && require(engine.value->runtimeStats().automaticRepaths == 2,
                      "only the two intersecting live routes must request a replan");
}

bool resultObservation() {
    BtsNavigationEngine engine{std::make_unique<NavigationEngine>()};
    auto provider = std::make_shared<Provider>();
    provider->fail = true;
    const auto region = engine.value->registerProvider(provider);
    const auto agent = engine.value->createAgent();
    if (!region || !agent)
        return false;
    BtsNavigationEngineRequest request{engine.value->navigateAsync(*agent, {1, 1, 1}, {9, 1, 1})};
    if (!request.value.waitFor(std::chrono::seconds(5)))
        return false;
    BtsNavigationEngineStartInfo output = BTS_NAVIGATION_ENGINE_START_INFO_INIT;
    output.request_id = 42;
    bool ok = refusesInsideAbi(
        [&] { return bts_navigation_engine_request_get_result(&request, &output); },
        "request result allocation escaped the C boundary");
    ok &= require(output.request_id == 42, "failed observation must not partly write its output");
    ok &= require(bts_navigation_engine_request_get_result(&request, &output)
                          == BTS_NAVIGATION_NO_PATH
                      && output.request_id != 0 && output.request_id != 42
                      && request.value.result()->message == std::string(256, 'x'),
                  "observation retry must preserve the terminal result and diagnostic");
    return ok;
}

bool worldMutation() {
    BtsNavigationEngine engine{std::make_unique<NavigationEngine>()};
    const auto region = engine.value->registerProvider(std::make_shared<Provider>());
    const auto agent = engine.value->createAgent();
    if (!region || !agent || !engine.value->navigate(*agent, {1, 1, 1}, {9, 1, 1}))
        return false;
    const BtsAabb bounds{{4, 0, 0}, {6, 2, 2}};
    bool ok = succeedsWithoutAllocation(
        [&] { return bts_navigation_engine_notify_changed(&engine, &bounds); },
        "world invalidation must not copy route buffers");

    BtsNavigationTemporaryObstacleObservation obstacle =
        BTS_NAVIGATION_TEMPORARY_OBSTACLE_OBSERVATION_INIT;
    obstacle.id = 1;
    obstacle.bounds = bounds;
    obstacle.delta_seconds = 0.1F;
    BtsNavigationTemporaryObstacleState state = BTS_NAVIGATION_TEMPORARY_OBSTACLE_ABSENT;
    // Observation nodes now use the budget resource's aligned upstream allocation, outside
    // this fixture's scalar-new injector. c-api-engine-memory exercises real budget refusal,
    // unchanged output, absent rejected records and recovery through this same ABI entry point.
    ok &= require(bts_navigation_engine_observe_temporary_obstacle(&engine, &obstacle, &state)
                          == BTS_NAVIGATION_SUCCESS
                      && state == BTS_NAVIGATION_TEMPORARY_OBSTACLE_OBSERVING,
                  "observation admission must preserve the C state contract");
    obstacle.delta_seconds = 100;
    if (bts_navigation_engine_observe_temporary_obstacle(&engine, &obstacle, &state)
        != BTS_NAVIGATION_SUCCESS)
        return false;
    ok &= succeedsWithoutAllocation(
        [&] { return bts_navigation_engine_remove_temporary_obstacle(&engine, obstacle.id); },
        "obstacle removal must propagate invalidation without copying routes");
    ok &= require(bts_navigation_engine_remove_temporary_obstacle(&engine, obstacle.id)
                      == BTS_NAVIGATION_INVALID_ARGUMENT,
                  "the obstacle must be absent after successful removal and invalidation");
    return ok;
}

bool volumeObstacleRemoval() {
    BtsNavigationEngine engine{std::make_unique<NavigationEngine>()};
    if (!engine.value->buildVolume(TriangleSoup{}, {{0, 0, 0}, {8, 8, 8}}, {1, 0, 1'024}))
        return false;
    if (engine.value->observeTemporaryObstacle({1, {{2, 2, 2}, {3, 3, 3}}, 0, 100})
        != NavigationTemporaryObstacleState::integrated)
        return false;
    const auto invalidations = engine.value->runtimeStats().localInvalidations;
    bool ok = refusesInsideAbi(
        [&] { return bts_navigation_engine_remove_temporary_obstacle(&engine, 1); },
        "Volume obstacle removal must contain preparation failures");
    ok &= require(engine.value->runtimeStats().localInvalidations == invalidations
                      && bts_navigation_engine_remove_temporary_obstacle(&engine, 1)
                             == BTS_NAVIGATION_SUCCESS
                      && bts_navigation_engine_remove_temporary_obstacle(&engine, 1)
                             == BTS_NAVIGATION_INVALID_ARGUMENT,
                  "refused removal must preserve its record and support exactly one retry");
    return ok;
}

bool deferredVolumeRemoval() {
    const auto built = Volume::empty({{0, 0, 0}, {8, 8, 8}}, {1, 0, 1'024});
    if (!built)
        return false;
    BtsNavigationVolume volume{built.volume};
    auto owner = std::make_unique<NavigationDynamicOcclusion>(built.volume);
    if (!owner->update({{2, 2, 2}}))
        return false;
    allocation_failure::armPersistent();
    owner.reset();
    if (!allocation_failure::disarm())
        return false;
    bool ok = refusesInsideAbi(
        [&] { return bts_navigation_volume_set_occupied(&volume, 1, 1, 1, 1); },
        "deferred Volume cleanup must contain preparation failures at the C boundary");
    ok &= require(bts_navigation_volume_set_occupied(&volume, 1, 1, 1, 1) == BTS_NAVIGATION_SUCCESS
                      && !built.volume->occupied({2, 2, 2}) && built.volume->occupied({1, 1, 1}),
                  "C mutation must retry deferred cleanup before applying the requested change");
    return ok;
}
} // namespace

int main() {
    bool ok = resultObservation();
    ok &= invalidationReachesEveryAgent();
    ok &= worldMutation();
    ok &= volumeObstacleRemoval();
    ok &= deferredVolumeRemoval();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}

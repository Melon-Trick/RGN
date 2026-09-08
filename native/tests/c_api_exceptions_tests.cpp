#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <memory>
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
    bool ok =
        refusesInsideAbi([&] { return bts_navigation_engine_notify_changed(&engine, &bounds); },
                         "world invalidation allocation escaped the C boundary");
    ok &= require(bts_navigation_engine_notify_changed(&engine, &bounds) == BTS_NAVIGATION_SUCCESS
                      && engine.value->route(*agent).has_value(),
                  "world invalidation must remain retryable after an observation-copy failure");

    BtsNavigationTemporaryObstacleObservation obstacle =
        BTS_NAVIGATION_TEMPORARY_OBSTACLE_OBSERVATION_INIT;
    obstacle.id = 1;
    obstacle.bounds = bounds;
    obstacle.delta_seconds = 0.1F;
    BtsNavigationTemporaryObstacleState state = BTS_NAVIGATION_TEMPORARY_OBSTACLE_ABSENT;
    ok &= refusesInsideAbi(
        [&] {
            return bts_navigation_engine_observe_temporary_obstacle(&engine, &obstacle, &state);
        },
        "obstacle admission allocation escaped the C boundary");
    ok &=
        require(state == BTS_NAVIGATION_TEMPORARY_OBSTACLE_ABSENT
                    && bts_navigation_engine_observe_temporary_obstacle(&engine, &obstacle, &state)
                           == BTS_NAVIGATION_SUCCESS
                    && state == BTS_NAVIGATION_TEMPORARY_OBSTACLE_OBSERVING,
                "failed obstacle admission must preserve the output and permit retry");
    obstacle.delta_seconds = 100;
    if (bts_navigation_engine_observe_temporary_obstacle(&engine, &obstacle, &state)
        != BTS_NAVIGATION_SUCCESS)
        return false;
    ok &= refusesInsideAbi(
        [&] { return bts_navigation_engine_remove_temporary_obstacle(&engine, obstacle.id); },
        "obstacle invalidation allocation escaped the C boundary");
    // Removal commits before invalidation. Containing the exception does not promise rollback.
    ok &= require(bts_navigation_engine_remove_temporary_obstacle(&engine, obstacle.id)
                          == BTS_NAVIGATION_INVALID_ARGUMENT
                      && bts_navigation_engine_notify_changed(&engine, &bounds)
                             == BTS_NAVIGATION_SUCCESS,
                  "committed removal must remain observable and invalidation retryable");
    return ok;
}
} // namespace

int main() {
    bool ok = resultObservation();
    ok &= worldMutation();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}

#include <beyond_the_stars/navigation/engine/navigation_engine.h>
#include <beyond_the_stars/navigation/engine/navigation_engine_settings.h>
#include <beyond_the_stars/navigation/engine/navigation_engine_types.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/geometry/triangle_soup.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/providers/i_navigation_provider.h>
#include <beyond_the_stars/navigation/runtime/movement_controller.h>
#include <beyond_the_stars/navigation/volume/volume_build_settings.h>

#include <cstdlib>
#include <iostream>
#include <memory>
#include <utility>

namespace {

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

class BoxProvider final : public beyond_the_stars::INavigationProvider {
public:
    explicit BoxProvider(beyond_the_stars::Aabb bounds) : bounds_(bounds) {}

    [[nodiscard]] beyond_the_stars::NavDomain domain() const noexcept override {
        return beyond_the_stars::navigation_domains::ground;
    }
    [[nodiscard]] bool valid() const noexcept override {
        return bounds_.valid();
    }
    [[nodiscard]] beyond_the_stars::Aabb bounds() const noexcept override {
        return bounds_;
    }
    [[nodiscard]] beyond_the_stars::PathResult
    findPath(beyond_the_stars::Vec3 start,
             beyond_the_stars::Vec3 goal,
             const beyond_the_stars::QueryOptions&) const override {
        using namespace beyond_the_stars;
        if (!bounds_.contains(start, 1.0e-4F) || !bounds_.contains(goal, 1.0e-4F))
            return {PathStatus::noPath, {}, "outside provider"};
        Path path;
        path.points = {{start}, {goal}};
        path.length = distance(start, goal);
        path.cost = path.length;
        return {PathStatus::success, std::move(path), {}};
    }

private:
    beyond_the_stars::Aabb bounds_;
};

bool driveToGoal(beyond_the_stars::NavigationEngine& engine,
                 beyond_the_stars::NavigationEngineAgentHandle agent,
                 beyond_the_stars::MovementState& state) {
    using namespace beyond_the_stars;
    for (std::size_t iteration = 0; iteration < 32; ++iteration) {
        const NavigationEngineFrame frame = engine.update(agent, state, 0.1F);
        if (frame.state == NavigationEngineAgentState::succeeded)
            return true;
        if (frame.state == NavigationEngineAgentState::failed
            || frame.state == NavigationEngineAgentState::cancelled) {
            std::cerr << "engine update failed: state=" << static_cast<int>(frame.state)
                      << " path_status=" << static_cast<int>(frame.pathStatus)
                      << " message=" << frame.message << '\n';
            return false;
        }
        if (frame.movement.valid) {
            state.position = frame.movement.target;
            state.velocity = {};
            state.acceleration = {};
        }
    }
    std::cerr << "engine did not reach its goal within the deterministic update budget\n";
    return false;
}

} // namespace

int main() {
    using namespace beyond_the_stars;
    bool ok = true;

    NavigationEngine engine;
    const NavigationRegionResult left = engine.registerProvider(
        std::make_shared<BoxProvider>(Aabb{{-4.0F, -2.0F, -2.0F}, {0.0F, 2.0F, 2.0F}}));
    const NavigationRegionResult right = engine.registerProvider(
        std::make_shared<BoxProvider>(Aabb{{0.0F, -2.0F, -2.0F}, {4.0F, 2.0F, 2.0F}}));
    const auto agent = engine.createAgent();
    MovementState movement;
    movement.position = {-3.0F, 0.0F, 0.0F};
    ok &= require(engine.valid() && left && right && agent && engine.regionCount() == 2
                      && engine.agentCount() == 1,
                  "engine facade must own valid regions and agents");
    if (agent) {
        const NavigationStartResult started =
            engine.navigate(*agent, movement.position, {3.0F, 0.0F, 0.0F});
        ok &= require(started && driveToGoal(engine, *agent, movement),
                      "engine facade must plan and follow across touching regions");
        const auto route = engine.route(*agent);
        ok &= require(route && route->segmentCount == 2 && route->transitionCount == 1,
                      "engine route view must preserve multi-region topology for tooling");
        const NavigationStartResult rejected =
            engine.navigate(*agent, movement.position, {100.0F, 0.0F, 0.0F});
        ok &= require(!rejected && rejected.status == NavigationEngineStatus::noRoute
                          && rejected.pathStatus == PathStatus::noPath && !rejected.message.empty(),
                      "engine navigation must expose the provider failure instead of accepting an "
                      "empty route");

        const NavigationEngineAgentHandle staleAgent = *agent;
        ok &= require(engine.destroyAgent(staleAgent) && !engine.destroyAgent(staleAgent)
                          && engine.status(staleAgent).state == NavigationEngineAgentState::unknown,
                      "engine agent handles must reject stale slots");
    }

    const NavigationRegionHandle staleRegion = left.region;
    ok &= require(engine.removeRegion(staleRegion) && !engine.removeRegion(staleRegion),
                  "engine region handles must reject stale slots");

    TriangleSoup emptyGeometry;
    NavigationEngine volumeEngine;
    VolumeBuildSettings volumeSettings;
    volumeSettings.voxelSize = 1.0F;
    volumeSettings.maximumVoxelCount = 64;
    const NavigationRegionResult volume = volumeEngine.buildVolume(
        emptyGeometry, {{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}}, volumeSettings);
    NavigationAgentSettings volumeAgentSettings;
    volumeAgentSettings.domains = {navigation_domains::volume};
    const auto volumeAgent = volumeEngine.createAgent(volumeAgentSettings);
    ok &= require(volume && volume.domain == navigation_domains::volume && volumeAgent,
                  "engine must build and register an SVO volume without manual provider wiring");
    if (volumeAgent) {
        MovementState volumeMovement;
        volumeMovement.position = {1.5F, 1.5F, 1.5F};
        const NavigationStartResult started =
            volumeEngine.navigate(*volumeAgent, volumeMovement.position, {2.5F, 2.5F, 2.5F});
        if (!started)
            std::cerr << "SVO navigation start failed: status=" << static_cast<int>(started.status)
                      << " path_status=" << static_cast<int>(started.pathStatus)
                      << " message=" << started.message << '\n';
        ok &= require(started && driveToGoal(volumeEngine, *volumeAgent, volumeMovement),
                      "engine-built SVO volume must use the standard planning and runtime path");
    }

#if defined(BEYONDTHESTARS_HAS_GROUND)
    TriangleSoup floor({
        {{-4.0F, -4.0F, 0.0F}, {4.0F, 4.0F, 0.0F}, {-4.0F, 4.0F, 0.0F}},
        {{-4.0F, -4.0F, 0.0F}, {4.0F, -4.0F, 0.0F}, {4.0F, 4.0F, 0.0F}},
    });
    NavigationEngine groundEngine;
    const NavigationRegionResult ground =
        groundEngine.buildGround(floor, {{-4.0F, -4.0F, -1.0F}, {4.0F, 4.0F, 2.0F}});
    const auto debug = groundEngine.captureGroundDebug(ground.region);
    ok &= require(ground && debug && !debug->polygons.empty()
                      && NavigationGroundSettings{}.buildSettings().maximumGeneratedLinks > 0,
                  "ground preset must build renderable data with traversal links enabled");
#endif

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}

#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_settings.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/providers/i_navigation_provider.h>
#include <beyond_the_stars/navigation/volume/volume_build_settings.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <ratio>
#include <utility>

namespace {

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

} // namespace

int main() {
    using namespace beyond_the_stars;
    using Clock = std::chrono::steady_clock;

    NavigationEngine engine;
    const auto setupStarted = Clock::now();
    const NavigationRegionResult left = engine.registerProvider(
        std::make_shared<BoxProvider>(Aabb{{-8.0F, -2.0F, -2.0F}, {0.0F, 2.0F, 2.0F}}));
    const NavigationRegionResult right = engine.registerProvider(
        std::make_shared<BoxProvider>(Aabb{{0.0F, -2.0F, -2.0F}, {8.0F, 2.0F, 2.0F}}));
    const auto agent = engine.createAgent();
    const double setupMicroseconds =
        std::chrono::duration<double, std::micro>(Clock::now() - setupStarted).count();
    if (!engine.valid() || !left || !right || !agent || engine.regionCount() != 2
        || engine.agentCount() != 1) {
        std::cerr << "navigation engine benchmark setup failed\n";
        return EXIT_FAILURE;
    }

    constexpr std::size_t queryCount = 1'000;
    std::uint64_t routeChecksum{};
    std::size_t succeeded{};
    const auto queriesStarted = Clock::now();
    for (std::size_t iteration = 0; iteration < queryCount; ++iteration) {
        const Vec3 start{-7.0F, 0.0F, 0.0F};
        const NavigationStartResult started = engine.navigate(*agent, start, {7.0F, 0.0F, 0.0F});
        const auto route = engine.route(*agent);
        if (!started || !route || route->segmentCount != 2 || route->transitionCount != 1) {
            std::cerr << "route invariant failed at query " << iteration
                      << ": start_status=" << static_cast<int>(started.status)
                      << " path_status=" << static_cast<int>(started.pathStatus)
                      << " segments=" << (route ? route->segmentCount : 0)
                      << " transitions=" << (route ? route->transitionCount : 0) << '\n';
            return EXIT_FAILURE;
        }

        MovementState movement;
        movement.position = start;
        for (std::size_t update = 0; update < 32; ++update) {
            const NavigationEngineFrame frame = engine.update(*agent, movement, 0.1F);
            routeChecksum += frame.segmentIndex + frame.segmentCount + route->path.points.size();
            if (frame.state == NavigationEngineAgentState::succeeded) {
                ++succeeded;
                break;
            }
            if (frame.state == NavigationEngineAgentState::failed
                || frame.state == NavigationEngineAgentState::cancelled) {
                std::cerr << "update invariant failed at query " << iteration << ", update "
                          << update << ": state=" << static_cast<int>(frame.state)
                          << " movement_valid=" << frame.movement.valid
                          << " message=" << frame.message << '\n';
                return EXIT_FAILURE;
            }
            if (frame.movement.valid) {
                movement.position = frame.movement.target;
                movement.velocity = {};
                movement.acceleration = {};
            }
        }
    }
    const double queryMilliseconds =
        std::chrono::duration<double, std::milli>(Clock::now() - queriesStarted).count();

    NavigationEngine volumeEngine;
    TriangleSoup emptyGeometry;
    VolumeBuildSettings volumeSettings;
    volumeSettings.voxelSize = 1.0F;
    volumeSettings.maximumVoxelCount = 262'144;
    const auto volumeSetupStarted = Clock::now();
    const NavigationRegionResult volumeRegion = volumeEngine.buildVolume(
        emptyGeometry, {{0.0F, 0.0F, 0.0F}, {40.0F, 4.0F, 4.0F}}, volumeSettings);
    NavigationAgentSettings volumeAgentSettings;
    volumeAgentSettings.domains = {navigation_domains::volume};
    const auto volumeAgent = volumeEngine.createAgent(volumeAgentSettings);
    const double volumeSetupMicroseconds =
        std::chrono::duration<double, std::micro>(Clock::now() - volumeSetupStarted).count();
    if (!volumeRegion || !volumeAgent) {
        std::cerr << "SVO engine benchmark setup failed\n";
        return EXIT_FAILURE;
    }

    std::uint64_t volumeRouteChecksum{};
    std::size_t volumeSucceeded{};
    std::size_t volumeCertified{};
    constexpr std::size_t volumeQueryCount = 10;
    const auto volumeQueriesStarted = Clock::now();
    for (std::size_t iteration = 0; iteration < volumeQueryCount; ++iteration) {
        const NavigationStartResult started =
            volumeEngine.navigate(*volumeAgent, {1.5F, 1.5F, 1.5F}, {38.5F, 1.5F, 1.5F});
        const auto route = volumeEngine.route(*volumeAgent);
        if (!started || !route || route->segmentCount != 1 || route->transitionCount != 0) {
            std::cerr << "SVO route invariant failed at query " << iteration << '\n';
            return EXIT_FAILURE;
        }
        volumeRouteChecksum += route->path.points.size() + route->segmentCount;
        const auto plan = volumeEngine.motionPlan(*volumeAgent);
        if (!plan || plan->status() != MotionPlanStatus::certifiedProvider || !plan->trajectory()
            || !plan->constraintStamp()
            || plan->constraintStamp()->domain != navigation_domains::volume
            || !plan->trajectory()->sample(plan->trajectory()->length())) {
            std::cerr << "SVO continuous motion certificate missing at query " << iteration << '\n';
            return EXIT_FAILURE;
        }
        ++volumeCertified;
        ++volumeSucceeded;
    }
    const double volumeQueryMilliseconds =
        std::chrono::duration<double, std::milli>(Clock::now() - volumeQueriesStarted).count();

    std::cout << "regions=" << engine.regionCount() << '\n'
              << "agents=" << engine.agentCount() << '\n'
              << "setup_us=" << setupMicroseconds << '\n'
              << "queries=" << queryCount << '\n'
              << "successful_queries=" << succeeded << '\n'
              << "query_total_ms=" << queryMilliseconds << '\n'
              << "query_average_us="
              << queryMilliseconds * 1'000.0 / static_cast<double>(queryCount) << '\n'
              << "route_checksum=" << routeChecksum << '\n'
              << "svo_regions=" << volumeEngine.regionCount() << '\n'
              << "svo_setup_us=" << volumeSetupMicroseconds << '\n'
              << "svo_queries=" << volumeQueryCount << '\n'
              << "svo_successful_queries=" << volumeSucceeded << '\n'
              << "svo_certified_queries=" << volumeCertified << '\n'
              << "svo_query_total_ms=" << volumeQueryMilliseconds << '\n'
              << "svo_query_average_us="
              << volumeQueryMilliseconds * 1'000.0 / static_cast<double>(volumeQueryCount) << '\n'
              << "svo_route_checksum=" << volumeRouteChecksum << '\n';
    return succeeded == queryCount && routeChecksum != 0 && volumeSucceeded == volumeQueryCount
                   && volumeRouteChecksum != 0
               ? EXIT_SUCCESS
               : EXIT_FAILURE;
}

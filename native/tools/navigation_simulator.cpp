#include <beyond_the_stars/navigation/navigation.h>

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <random>
#include <string_view>
#include <vector>

namespace {
std::size_t argument(int argc, char** argv, std::string_view name,
                     std::size_t fallback) {
    for (int index = 1; index + 1 < argc; ++index)
        if (argv[index] == name)
            return static_cast<std::size_t>(std::strtoull(argv[index + 1], nullptr, 10));
    return fallback;
}
}

int main(int argc, char** argv) {
    using namespace beyond_the_stars;
    const std::size_t agentCount = argument(argc, argv, "--agents", 128);
    const std::size_t steps = argument(argc, argv, "--steps", 100);
    const std::size_t seed = argument(argc, argv, "--seed", 42);
    if (agentCount == 0 || steps == 0) return EXIT_FAILURE;

    const auto world = Volume::empty(
        {{-16.0F, -16.0F, -4.0F}, {16.0F, 16.0F, 4.0F}},
        {1.0F, 0.0F, 250'000});
    if (!world) return EXIT_FAILURE;
    std::mt19937 random(static_cast<std::mt19937::result_type>(seed));
    std::uniform_int_distribution<int> coordinate(-11, 10);
    for (std::size_t obstacle = 0; obstacle < 30; ++obstacle) {
        const float x = static_cast<float>(coordinate(random));
        const float y = static_cast<float>(coordinate(random));
        world.volume->setOccupied(
            {{x, y, -4.0F}, {x + 1.0F, y + 1.0F, 4.0F}}, true);
    }

    VolumeRegistry registry;
    if (!registry.registerVolume(world.volume)) return EXIT_FAILURE;
    const auto snapshot = registry.captureSnapshot();
    NavigationQueryScheduler scheduler({4, std::max<std::size_t>(agentCount, 32)});
    std::vector<NavigationQueryHandle> queries;
    queries.reserve(agentCount);
    constexpr float tau = 6.28318530717958647692F;
    const auto started = std::chrono::steady_clock::now();
    for (std::size_t index = 0; index < agentCount; ++index) {
        const float angle = tau * static_cast<float>(index) /
                            static_cast<float>(agentCount);
        AsyncNavigationQuery query;
        query.snapshot = snapshot;
        query.start = {std::cos(angle) * 14.0F, std::sin(angle) * 14.0F, 0.5F};
        query.goal = {-query.start.x, -query.start.y, query.start.z};
        query.options.traversal.agentRadius = 0.25F;
        query.options.search.maximumExpandedNodes = 100'000;
        query.maximumRuntime = std::chrono::seconds(2);
        queries.push_back(scheduler.submit(std::move(query)));
    }
    std::size_t paths{};
    for (const auto& query : queries)
        if (query.waitFor(std::chrono::seconds(10)) && query.result() && *query.result())
            ++paths;
    const auto queryMilliseconds = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - started).count();

#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    ContextSteeringSettings steeringSettings;
    steeringSettings.timeStep = 0.05F;
    ContextSteeringSystem steering(steeringSettings);
    std::vector<AgentId> agents;
    agents.reserve(agentCount);
    for (std::size_t index = 0; index < agentCount; ++index) {
        const float angle = tau * static_cast<float>(index) /
                            static_cast<float>(agentCount);
        const Vec3 position{std::cos(angle) * 14.0F,
                            std::sin(angle) * 14.0F, 0.5F};
        ContextSteeringAgentSettings settings;
        settings.radius = 0.2F;
        settings.maximumSpeed = 2.0F;
        settings.group = static_cast<SteeringGroupId>(index % 4 + 1);
        const auto id = steering.addAgent(position, settings);
        if (id) {
            steering.setPreferredVelocity(*id, (-position).normalized() * 2.0F);
            agents.push_back(*id);
        }
    }
    const auto crowdStarted = std::chrono::steady_clock::now();
    for (std::size_t step = 0; step < steps; ++step)
        if (!steering.step(*world.volume)) return EXIT_FAILURE;
    const auto crowdMilliseconds = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - crowdStarted).count();
#else
    const double crowdMilliseconds{};
#endif

    std::cout << "agents,paths,query_ms,steps,crowd_ms,snapshot_generation\n"
              << agentCount << ',' << paths << ',' << queryMilliseconds << ','
              << steps << ',' << crowdMilliseconds << ','
              << snapshot->generation() << '\n';
    return paths > 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

#include <beyond_the_stars/navigation/navigation.h>

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <ratio>
#include <utility>
#include <vector>

int main() {
    using namespace beyond_the_stars;
    using Clock = std::chrono::steady_clock;
    const auto world =
        Volume::empty({{-16.0F, -16.0F, -4.0F}, {16.0F, 16.0F, 4.0F}}, {1.0F, 0.0F, 250'000});
    if (!world)
        return EXIT_FAILURE;
    for (int x = -8; x <= 8; x += 8)
        world.volume->setOccupied(
            {{static_cast<float>(x), -2.0F, -4.0F}, {static_cast<float>(x + 1), 2.0F, 4.0F}}, true);

    VolumeRegistry registry;
    if (!registry.registerVolume(world.volume))
        return EXIT_FAILURE;
    const auto snapshotStart = Clock::now();
    const auto snapshot = registry.captureSnapshot();
    const double snapshotMs =
        std::chrono::duration<double, std::milli>(Clock::now() - snapshotStart).count();

    constexpr std::size_t queryCount = 24;
    NavigationQueryScheduler scheduler({4, queryCount});
    std::vector<NavigationQueryHandle> handles;
    handles.reserve(queryCount);
    const auto queryStart = Clock::now();
    for (std::size_t index = 0; index < queryCount; ++index) {
        const float offset = static_cast<float>(index % 8) - 4.0F;
        AsyncNavigationQuery query;
        query.snapshot = snapshot;
        query.start = {-14.0F, offset, 0.5F};
        query.goal = {14.0F, -offset, 0.5F};
        query.options.search.maximumExpandedNodes = 100'000;
        // This benchmark validates scheduler throughput, not deadline cancellation. Keep the
        // deadline above slow debug/sanitizer execution so machine load cannot change success.
        query.maximumRuntime = std::chrono::seconds(30);
        handles.push_back(scheduler.submit(std::move(query)));
    }
    std::size_t completed{};
    for (const auto& handle : handles)
        if (handle.waitFor(std::chrono::seconds(60)) && handle.result()
            && static_cast<bool>(*handle.result()))
            ++completed;
    const double queriesMs =
        std::chrono::duration<double, std::milli>(Clock::now() - queryStart).count();

    constexpr int crowdSteps = 10;
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    ContextSteeringSettings settings;
    ContextSteeringSystem crowd(settings);
    constexpr std::size_t crowdSize = 200;
    std::vector<AgentId> crowdAgents;
    crowdAgents.reserve(crowdSize);
    for (std::size_t index = 0; index < crowdSize; ++index) {
        const float angle = math::tau * static_cast<float>(index) / static_cast<float>(crowdSize);
        const Vec3 position{std::cos(angle) * 14.0F, std::sin(angle) * 14.0F, 0.5F};
        ContextSteeringAgentSettings agent;
        agent.radius = 0.15F;
        const auto id = crowd.addAgent(position, agent);
        if (id) {
            crowdAgents.push_back(*id);
            crowd.setPreferredVelocity(*id, (-position).normalized() * 2.0F);
        }
    }
    const auto crowdStart = Clock::now();
    for (int step = 0; step < crowdSteps; ++step)
        if (!crowd.step(*world.volume))
            return EXIT_FAILURE;
    const double crowdMs =
        std::chrono::duration<double, std::milli>(Clock::now() - crowdStart).count();
    double crowdChecksum{};
    for (const AgentId id : crowdAgents) {
        const auto state = crowd.state(id);
        if (!state)
            return EXIT_FAILURE;
        crowdChecksum += static_cast<double>(state->position.x) * 3.0
                         + static_cast<double>(state->position.y) * 5.0
                         + static_cast<double>(state->position.z) * 7.0
                         + static_cast<double>(state->velocity.x) * 11.0
                         + static_cast<double>(state->velocity.y) * 13.0
                         + static_cast<double>(state->velocity.z) * 17.0;
    }
    const bool crowdComplete = crowdAgents.size() == crowdSize;
#else
    constexpr std::size_t crowdSize{};
    const double crowdMs{};
    const double crowdChecksum{};
    constexpr bool crowdComplete = true;
#endif

    std::cout << "snapshot_ms=" << snapshotMs << '\n'
              << "async_queries=" << queryCount << '\n'
              << "async_completed=" << completed << '\n'
              << "async_total_ms=" << queriesMs << '\n'
              << "crowd_agents=" << crowdSize << '\n'
              << "crowd_steps=" << crowdSteps << '\n'
              << "crowd_total_ms=" << crowdMs << '\n'
              << "crowd_checksum=" << crowdChecksum << '\n';
    return completed == queryCount && crowdComplete ? EXIT_SUCCESS : EXIT_FAILURE;
}

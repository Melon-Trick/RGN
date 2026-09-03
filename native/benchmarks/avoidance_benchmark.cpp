#include <beyond_the_stars/navigation/navigation.h>

#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <ratio>
#include <vector>

namespace {

struct Measurement {
    double milliseconds{};
    double nanosecondsPerAgentStep{};
    std::uint64_t checksum{};
};

Measurement measure(std::size_t agentCount, std::size_t stepCount) {
    using namespace beyond_the_stars;
    AvoidanceSettings settings;
    settings.timeStep = 0.05F;
    settings.defaultRadius = 0.2F;
    settings.defaultMaximumSpeed = 2.0F;
    settings.neighbourDistance = 6.0F;
    settings.maximumNeighbours = 24;
    LocalAvoidanceSystem system(settings);
    std::vector<AgentId> agents;
    agents.reserve(agentCount);
    for (std::size_t index = 0; index < agentCount; ++index) {
        const float angle = math::tau * static_cast<float>(index) / static_cast<float>(agentCount);
        const Vec3 position{std::cos(angle) * 20.0F, std::sin(angle) * 20.0F, 0.0F};
        const auto agent = system.addAgent(position);
        if (!agent || !system.setPreferredVelocity(*agent, (-position).normalized() * 2.0F))
            return {};
        agents.push_back(*agent);
    }

    const auto started = std::chrono::steady_clock::now();
    for (std::size_t step = 0; step < stepCount; ++step) {
        if (!system.step())
            return {};
    }
    const double elapsed =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started)
            .count();
    std::uint64_t checksum{};
    for (const AgentId agent : agents) {
        const auto position = system.position(agent);
        if (!position)
            return {};
        checksum +=
            static_cast<std::uint64_t>(std::llround((position->length() + 100.0F) * 1'000.0F));
    }
    return {elapsed, elapsed * 1.0e6 / static_cast<double>(agentCount * stepCount), checksum};
}

} // namespace

int main() {
    constexpr std::size_t stepCount = 20;
    const Measurement small = measure(64, stepCount);
    const Measurement medium = measure(256, stepCount);
    const Measurement large = measure(1'024, stepCount);
    if (small.checksum == 0 || medium.checksum == 0 || large.checksum == 0)
        return EXIT_FAILURE;
    std::cout << "steps=" << stepCount << '\n'
              << "agents_64_total_ms=" << small.milliseconds << '\n'
              << "agents_64_ns_per_agent_step=" << small.nanosecondsPerAgentStep << '\n'
              << "agents_256_total_ms=" << medium.milliseconds << '\n'
              << "agents_256_ns_per_agent_step=" << medium.nanosecondsPerAgentStep << '\n'
              << "agents_1024_total_ms=" << large.milliseconds << '\n'
              << "agents_1024_ns_per_agent_step=" << large.nanosecondsPerAgentStep << '\n'
              << "checksum=" << small.checksum + medium.checksum + large.checksum << '\n';
    return EXIT_SUCCESS;
}

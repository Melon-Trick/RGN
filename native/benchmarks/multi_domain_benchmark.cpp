#include <beyond_the_stars/navigation/navigation.h>

#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <ratio>
#include <utility>
#include <vector>

namespace {

class LinearProvider final : public beyond_the_stars::INavigationProvider {
public:
    LinearProvider(beyond_the_stars::Aabb bounds, beyond_the_stars::VolumeId volume)
        : bounds_(bounds), volume_(volume) {}

    [[nodiscard]] beyond_the_stars::NavDomain domain() const noexcept override {
        return beyond_the_stars::navigation_domains::volume;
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
        if (!bounds_.contains(start, 1.0e-3F) || !bounds_.contains(goal, 1.0e-3F))
            return {PathStatus::noPath, {}, {}};
        Path path;
        path.points = {{start, volume_, {}}, {goal, volume_, {}}};
        path.length = distance(start, goal);
        path.cost = path.length;
        return {PathStatus::success, std::move(path), {}};
    }

private:
    beyond_the_stars::Aabb bounds_;
    beyond_the_stars::VolumeId volume_{};
};

} // namespace

int main() {
    using namespace beyond_the_stars;
    using Clock = std::chrono::steady_clock;
    constexpr std::size_t providerCount = 256;
    constexpr std::size_t queryCount = 50;

    MultiDomainPlanner planner;
    std::vector<NavProviderId> providers;
    providers.reserve(providerCount);
    const auto buildStarted = Clock::now();
    for (std::size_t index = 0; index < providerCount; ++index) {
        const float origin = static_cast<float>(index) * 2.0F;
        const auto provider = planner.registerProvider(std::make_shared<LinearProvider>(
            Aabb{{origin, 0.0F, 0.0F}, {origin + 1.0F, 1.0F, 1.0F}},
            static_cast<VolumeId>(index + 1)));
        if (!provider)
            return EXIT_FAILURE;
        providers.push_back(*provider);
    }
    for (std::size_t index = 0; index + 1 < providerCount; ++index) {
        const float origin = static_cast<float>(index) * 2.0F;
        NavDomainTransition transition;
        transition.fromProvider = providers[index];
        transition.toProvider = providers[index + 1];
        transition.entry = {origin + 0.9F, 0.5F, 0.5F};
        transition.exit = {origin + 2.1F, 0.5F, 0.5F};
        transition.action = NavAction::fromName("benchmark.transfer");
        if (!planner.addTransition(transition))
            return EXIT_FAILURE;
    }
    const double buildMilliseconds =
        std::chrono::duration<double, std::milli>(Clock::now() - buildStarted).count();

    const Vec3 start{0.1F, 0.5F, 0.5F};
    const Vec3 goal{static_cast<float>(providerCount - 1) * 2.0F + 0.9F, 0.5F, 0.5F};
    std::size_t succeeded{};
    std::uint64_t checksum{};
    const auto queriesStarted = Clock::now();
    for (std::size_t iteration = 0; iteration < queryCount; ++iteration) {
        const MultiDomainPathResult result = planner.findPath(start, goal);
        if (!result)
            continue;
        ++succeeded;
        checksum += result.highLevelExpansions;
        checksum += result.transitions.size();
        checksum += result.query.path.points.size();
    }
    const double queryMilliseconds =
        std::chrono::duration<double, std::milli>(Clock::now() - queriesStarted).count();

    std::cout << "providers=" << providerCount << '\n'
              << "transitions=" << providerCount - 1 << '\n'
              << "build_ms=" << buildMilliseconds << '\n'
              << "queries=" << queryCount << '\n'
              << "queries_succeeded=" << succeeded << '\n'
              << "query_total_ms=" << queryMilliseconds << '\n'
              << "query_average_us="
              << queryMilliseconds * 1'000.0 / static_cast<double>(queryCount) << '\n'
              << "checksum=" << checksum << '\n';
    return succeeded == queryCount ? EXIT_SUCCESS : EXIT_FAILURE;
}

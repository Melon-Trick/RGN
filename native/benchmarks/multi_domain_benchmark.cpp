#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/navigation.h>

#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <ratio>
#include <string_view>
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

int main(int argc, char** argv) {
    using namespace beyond_the_stars;
    using Clock = std::chrono::steady_clock;
    constexpr std::size_t spineProviderCount = 128;
    constexpr std::size_t branchDepth = 6;
    constexpr std::size_t providerCount = spineProviderCount * (branchDepth + 1U);
    constexpr std::size_t queryCount = 50;

    const bool budgeted = argc == 2 && std::string_view(argv[1]) == "--budgeted";
    if (argc > 1 && !budgeted) {
        std::cerr << "usage: multi-domain-benchmark [--budgeted]\n";
        return EXIT_FAILURE;
    }
    auto budget = budgeted ? std::make_shared<RetainedMemoryBudget>(16U * 1024U * 1024U) : nullptr;
    MultiDomainPlanner planner(NavigationTransitionGenerationSettings{}, budget);
    std::vector<NavProviderId> spine;
    spine.reserve(spineProviderCount);
    std::vector<std::vector<NavProviderId>> branches(spineProviderCount);
    const auto buildStarted = Clock::now();
    {
        auto transaction = planner.beginGraphTransaction();
        for (std::size_t index = 0; index < spineProviderCount; ++index) {
            const float origin = static_cast<float>(index) * 2.0F;
            const auto provider = planner.registerProvider(std::make_shared<LinearProvider>(
                Aabb{{origin, 0.0F, 0.0F}, {origin + 1.0F, 1.0F, 1.0F}},
                static_cast<VolumeId>(index + 1)));
            if (!provider)
                return EXIT_FAILURE;
            spine.push_back(*provider);
            branches[index].reserve(branchDepth);
            for (std::size_t depth = 0; depth < branchDepth; ++depth) {
                const float branchOrigin = static_cast<float>(depth + 1U) * 2.0F;
                const auto branch = planner.registerProvider(std::make_shared<LinearProvider>(
                    Aabb{{origin, branchOrigin, 0.0F}, {origin + 1.0F, branchOrigin + 1.0F, 1.0F}},
                    static_cast<VolumeId>(spineProviderCount + index * branchDepth + depth + 1U)));
                if (!branch)
                    return EXIT_FAILURE;
                branches[index].push_back(*branch);
            }
        }
        for (std::size_t index = 0; index + 1 < spineProviderCount; ++index) {
            const float origin = static_cast<float>(index) * 2.0F;
            NavDomainTransition transition;
            transition.fromProvider = spine[index];
            transition.toProvider = spine[index + 1];
            transition.entry = {origin + 0.9F, 0.5F, 0.5F};
            transition.exit = {origin + 2.1F, 0.5F, 0.5F};
            transition.action = NavAction::fromName("benchmark.transfer");
            if (!planner.addTransition(transition))
                return EXIT_FAILURE;
        }
        for (std::size_t index = 0; index < spineProviderCount; ++index) {
            const float origin = static_cast<float>(index) * 2.0F;
            for (std::size_t depth = 0; depth < branchDepth; ++depth) {
                const float sourceY = static_cast<float>(depth) * 2.0F;
                NavDomainTransition branch;
                branch.fromProvider = depth == 0 ? spine[index] : branches[index][depth - 1U];
                branch.toProvider = branches[index][depth];
                branch.entry = {origin + 0.5F, sourceY + 0.9F, 0.5F};
                branch.exit = {origin + 0.5F, sourceY + 2.1F, 0.5F};
                branch.action = NavAction::fromName("benchmark.decoy");
                branch.bidirectional = true;
                if (!planner.addTransition(branch))
                    return EXIT_FAILURE;
            }
        }
        transaction.commit();
    }
    const double buildMilliseconds =
        std::chrono::duration<double, std::milli>(Clock::now() - buildStarted).count();

    const Vec3 start{0.1F, 0.5F, 0.5F};
    const Vec3 goal{static_cast<float>(spineProviderCount - 1U) * 2.0F + 0.9F, 0.5F, 0.5F};
    std::size_t succeeded{};
    std::uint64_t checksum{};
    std::uint64_t expansionChecksum{};
    const auto queriesStarted = Clock::now();
    for (std::size_t iteration = 0; iteration < queryCount; ++iteration) {
        const MultiDomainPathResult result = planner.findPath(start, goal);
        if (!result)
            continue;
        ++succeeded;
        expansionChecksum += result.highLevelExpansions;
        checksum += result.highLevelExpansions;
        checksum += result.transitions.size();
        checksum += result.query.path.points.size();
    }
    const double queryMilliseconds =
        std::chrono::duration<double, std::milli>(Clock::now() - queriesStarted).count();

    std::cout << "providers=" << providerCount << '\n'
              << "spine_providers=" << spineProviderCount << '\n'
              << "decoy_branch_depth=" << branchDepth << '\n'
              << "transitions=" << spineProviderCount - 1U + spineProviderCount * branchDepth
              << '\n'
              << "build_ms=" << buildMilliseconds << '\n'
              << "queries=" << queryCount << '\n'
              << "queries_succeeded=" << succeeded << '\n'
              << "query_total_ms=" << queryMilliseconds << '\n'
              << "query_average_us="
              << queryMilliseconds * 1'000.0 / static_cast<double>(queryCount) << '\n'
              << "high_level_expansions_average=" << expansionChecksum / queryCount << '\n'
              << "checksum=" << checksum << '\n';
    if (budget)
        std::cout << "query_budget_bytes=" << budget->maximum() << '\n'
                  << "query_budget_used_after=" << budget->used() << '\n';
    return succeeded == queryCount && (!budget || budget->used() == 0) ? EXIT_SUCCESS
                                                                       : EXIT_FAILURE;
}

#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/navigation.h>

#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <optional>
#include <ratio>
#include <string_view>
#include <utility>
#include <vector>

#include "allocation_probe.h"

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

int guidedPublicationBenchmark(bool batched) {
    using namespace beyond_the_stars;
    constexpr std::size_t linkCount = 64;
    constexpr std::size_t guideCount = 4096;
    constexpr std::size_t publications = 30;
    MultiDomainPlanner planner;
    planner.disableAutomaticTransitions();
    auto source = std::make_shared<LinearProvider>(Aabb{{0, 0, 0}, {1, 1, 1}}, 1);
    const auto from = planner.registerProvider(source);
    const auto to =
        planner.registerProvider(std::make_shared<LinearProvider>(Aabb{{2, 0, 0}, {3, 1, 1}}, 2));
    if (!from || !to)
        return EXIT_FAILURE;
    {
        auto transaction = planner.beginGraphTransaction();
        for (std::size_t index = 0; index < linkCount; ++index) {
            NavDomainTransition link;
            link.fromProvider = *from;
            link.toProvider = *to;
            link.entry = {0.9F, 0.5F, 0.5F};
            link.exit = {2.1F, 0.5F, 0.5F};
            link.bidirectional = true;
            link.action = NavAction::fromName("benchmark.guided");
            link.constraint.motion = NavigationTransitionMotion::guided;
            link.constraint.maximumSpeed = 5;
            link.constraint.guidePoints.reserve(guideCount);
            for (std::size_t point = 0; point < guideCount; ++point)
                link.constraint.guidePoints.push_back(
                    lerp(link.entry,
                         link.exit,
                         static_cast<float>(point) / static_cast<float>(guideCount - 1)));
            if (!planner.addTransition(std::move(link)))
                return EXIT_FAILURE;
        }
        transaction.commit();
    }
    allocation_probe::allocations = 0;
    allocation_probe::allocatedBytes = 0;
    allocation_probe::measuring = true;
    const auto start = std::chrono::steady_clock::now();
    for (std::size_t iteration = 0; iteration < publications; ++iteration) {
        std::optional<MultiDomainPlanner::GraphTransaction> transaction;
        if (batched)
            transaction.emplace(planner.beginGraphTransaction());
        if (!planner.replaceProvider(*from, source))
            return EXIT_FAILURE;
        if (transaction)
            transaction->commit();
    }
    const auto elapsed =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    allocation_probe::measuring = false;
    const auto forward = planner.findPath({0.1F, 0.5F, 0.5F}, {2.9F, 0.5F, 0.5F});
    const auto reverse = planner.findPath({2.9F, 0.5F, 0.5F}, {0.1F, 0.5F, 0.5F});
    if (!forward || !reverse || forward.transitions.size() != 1 || reverse.transitions.size() != 1)
        return EXIT_FAILURE;
    const auto& front = forward.transitions.front().constraint.guidePoints;
    const auto& back = reverse.transitions.front().constraint.guidePoints;
    if (front.size() != guideCount || back.size() != guideCount)
        return EXIT_FAILURE;
    for (std::size_t index = 0; index < guideCount; ++index)
        if (front[index] != back[guideCount - 1 - index])
            return EXIT_FAILURE;
    std::cout << "links=" << linkCount << '\n'
              << "guide_points_per_link=" << guideCount << '\n'
              << "publications=" << publications << '\n'
              << "publication_ms=" << elapsed << '\n'
              << "publication_allocations=" << allocation_probe::allocations << '\n'
              << "publication_allocated_bytes=" << allocation_probe::allocatedBytes << '\n'
              << "forward_reverse_points_verified=" << guideCount << '\n';
    // Structural regression guard, independent of CPU speed: 30 metadata republications must
    // allocate less than one full rail payload. Reintroducing graph/checkpoint rail copies fails.
    if (allocation_probe::allocatedBytes >= linkCount * guideCount * sizeof(Vec3)) {
        std::cerr << "publication duplicated rail-sized storage\n";
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--link-publication")
        return guidedPublicationBenchmark(true);
    if (argc == 2 && std::string_view(argv[1]) == "--standalone-publication")
        return guidedPublicationBenchmark(false);
    using namespace beyond_the_stars;
    using Clock = std::chrono::steady_clock;
    constexpr std::size_t spineProviderCount = 128;
    constexpr std::size_t branchDepth = 6;
    constexpr std::size_t providerCount = spineProviderCount * (branchDepth + 1U);
    constexpr std::size_t queryCount = 50;

    const bool budgeted = argc == 2 && std::string_view(argv[1]) == "--budgeted";
    if (argc > 1 && !budgeted) {
        std::cerr << "usage: multi-domain-benchmark "
                     "[--budgeted|--link-publication|--standalone-publication]\n";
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
    const auto retainedLinkBytes = budget ? budget->used() : 0;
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
                  << "retained_link_payload_bytes=" << retainedLinkBytes << '\n'
                  << "query_budget_used_after=" << budget->used() << '\n';
    return succeeded == queryCount && (!budget || budget->used() == retainedLinkBytes)
               ? EXIT_SUCCESS
               : EXIT_FAILURE;
}

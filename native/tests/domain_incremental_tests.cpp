#include <beyond_the_stars/planning/incremental/navigation_domain_routes.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_planner.h>

#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <utility>

#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/query_options.h"
#include "beyond_the_stars/planning/incremental/navigation_incremental_routes.h"

using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
class Provider final : public INavigationProvider {
public:
    explicit Provider(Aabb bounds) : box(bounds) {}
    Aabb box;
    mutable std::uint64_t version{1};
    float multiplier{1};
    bool blocked{}, mutate{};
    mutable std::size_t estimates{}, materializations{};
    [[nodiscard]] NavDomain domain() const noexcept override {
        return navigation_domains::volume;
    }
    [[nodiscard]] bool valid() const noexcept override {
        return true;
    }
    [[nodiscard]] Aabb bounds() const noexcept override {
        return box;
    }
    [[nodiscard]] std::uint64_t revision() const noexcept override {
        return version;
    }
    [[nodiscard]] PathResult
    findPath(Vec3 start, Vec3 goal, const QueryOptions& options) const override {
        ++materializations;
        if (blocked || options.traversal.agentRadius > 1 || !box.contains(start)
            || !box.contains(goal))
            return {PathStatus::noPath, {}, {}};
        Path path;
        path.points = {{start, 0, {}}, {goal, 0, {}}};
        path.length = distance(start, goal);
        path.cost = path.length * multiplier;
        return {PathStatus::success, std::move(path), {}};
    }
    [[nodiscard]] PathEstimate
    estimatePath(Vec3 start, Vec3 goal, const QueryOptions& options) const override {
        ++estimates;
        PathEstimate result;
        result.status = blocked || options.traversal.agentRadius > 1 || !box.contains(start)
                                || !box.contains(goal)
                            ? PathStatus::noPath
                            : PathStatus::success;
        result.endpoint = goal;
        result.cost = distance(start, goal) * multiplier;
        if (mutate)
            ++version;
        return result;
    }
};
void exercise(IncrementalAlgorithm algorithm, bool flow) {
    MultiDomainPlanner planner;
    planner.disableAutomaticTransitions();
    auto first = std::make_shared<Provider>(Aabb{{0, 0, 0}, {10, 10, 10}});
    auto second = std::make_shared<Provider>(Aabb{{20, 0, 0}, {30, 10, 10}});
    auto third = std::make_shared<Provider>(Aabb{{40, 0, 0}, {50, 10, 10}});
    const auto a = planner.registerProvider(first), b = planner.registerProvider(second),
               c = planner.registerProvider(third);
    require(a && b && c, "provider registration");
    NavDomainTransition edge;
    edge.fromProvider = *a;
    edge.toProvider = *b;
    edge.entry = {9, 5, 5};
    edge.exit = {21, 5, 5};
    edge.bidirectional = true;
    const auto firstLink = planner.addTransition(edge);
    edge.fromProvider = *b;
    edge.toProvider = *c;
    edge.entry = {29, 5, 5};
    edge.exit = {41, 5, 5};
    const auto secondLink = planner.addTransition(edge);
    require(firstLink && secondLink, "transition registration");
    auto retained = std::make_shared<NavigationDomainRoutes>(
        NavigationIncrementalSettings{}.strategy(algorithm), flow);
    MultiDomainSettings settings;
    settings.incremental(retained);
    QueryOptions options;
    options.search.allowPartial = false;
    const Vec3 start{1, 5, 5}, goal{49, 5, 5};
    const auto compare = [&](Vec3 from, Vec3 to) {
        const auto expected = planner.findPath(from, to, options);
        const auto actual = planner.findPath(from, to, options, settings);
        require(actual.query.status == expected.query.status, "retained reachability differs");
        if (actual.query.status == PathStatus::success) {
            require(std::abs(actual.query.path.cost - expected.query.path.cost) < 1.e-4F,
                    "retained fine route cost differs");
            require(actual.segments.size() == expected.segments.size()
                        && actual.transitions.size() == expected.transitions.size(),
                    "lost route metadata");
            for (const auto& segment : actual.segments)
                require(segment.providerRevision == planner.provider(segment.provider)->revision(),
                        "lost provider provenance");
        }
        return actual;
    };
    require(compare(start, goal).query.status == PathStatus::success, "initial route");
    require(retained->info().expandedNodes > 0,
            "field repair work must remain visible in diagnostics");
    const auto admittedGeneration = retained->info().generation;
    auto invalid = options;
    invalid.execution.memoryBudget = std::make_shared<RetainedMemoryBudget>(1024 * 1024);
    invalid.traversal.agentRadius = -1;
    require(planner.findPath(start, goal, invalid, settings).query.status
                    == PathStatus::invalidRequest
                && retained->info().generation == admittedGeneration,
            "invalid query must not switch the retained ledger or erase its state");
    const auto secondEstimates = second->estimates;
    const auto secondMaterializations = second->materializations;
    require(planner.findPath({2, 5, 5}, goal, options, settings).query.status
                == PathStatus::success,
            "moving source route");
    require(second->estimates == secondEstimates
                && second->materializations > secondMaterializations,
            "fine costs must be reused but selected paths freshly materialized");
    require(compare({-100, 0, 0}, goal).query.status == PathStatus::invalidRequest,
            "outside start contract");
    second->blocked = true;
    ++second->version;
    require(compare(start, goal).query.status == PathStatus::noPath,
            "edited terrain must invalidate cached connectivity");
    second->blocked = false;
    ++second->version;
    require(compare(start, goal).query.status == PathStatus::success,
            "restored terrain must repair retained costs");
    compare(goal, start);
    options.traversal.agentRadius = 2;
    require(compare(start, goal).query.status == PathStatus::noPath,
            "new body must not reuse old fine costs");
    options.traversal.agentRadius = .1F;
    compare(start, goal);
    second->mutate = true;
    ++second->version;
    require(planner.findPath(start, goal, options, settings).query.status
                == PathStatus::staleVolume,
            "mixed terrain revisions must refuse publication");
    second->mutate = false;
    compare(start, goal);
    require(planner.removeTransition(*secondLink), "remove transition");
    require(compare(start, goal).query.status == PathStatus::noPath,
            "graph mutation must invalidate cached passage");
    options.execution.cancellationFlag = std::make_shared<std::atomic_bool>(true);
    require(planner.findPath(start, goal, options, settings).query.status == PathStatus::cancelled,
            "cancelled retained query");
    retained->clear();
}
} // namespace
int main() {
    try {
        for (const auto algorithm :
             {IncrementalAlgorithm::reverseLpa, IncrementalAlgorithm::dStarLite})
            for (bool flow : {false, true})
                exercise(algorithm, flow);
        std::cout << "retained domain contracts passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/framework/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/planning/incremental/navigation_domain_routes.h>
#include <beyond_the_stars/planning/incremental/navigation_provider_routes.h>
#include <beyond_the_stars/planning/search/navigation_query_filter.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>

#include "beyond_the_stars/engine/navigation_engine_runtime.h"
#include "beyond_the_stars/engine/navigation_engine_settings.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/query_options.h"
#include "beyond_the_stars/planning/incremental/navigation_incremental_routes.h"
#include "beyond_the_stars/world/volume/volume_build_settings.h"

using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
class ClosedGate final : public NavigationQueryFilter {
public:
    bool allow(const Volume&, Int3 from, Int3 to) const noexcept override {
        return (from.x < 8) == (to.x < 8);
    }
};
void replacementWithSameRevision() {
    const auto makeSource = [](int passage) {
        auto result = Volume::empty({{0, 0, 0}, {8, 8, 8}}, VolumeBuildSettings{1});
        require(static_cast<bool>(result), "replacement fixture");
        for (int y = 0; y < 8; ++y)
            for (int z = 0; z < 8; ++z)
                if (y != passage || z != 1)
                    require(result.volume->setOccupied(Int3{4, y, z}, true), "replacement wall");
        return std::make_shared<VolumeNavigationProvider>(result.volume);
    };
    const auto first = makeSource(1), second = makeSource(6);
    require(first->queryRevision() == second->queryRevision(),
            "independent equal revision fixture");
    QueryOptions options;
    options.search.algorithm = SearchAlgorithm::dijkstra;
    options.search.connectivity = 6;
    options.search.allowPartial = false;
    options.traversal.agentRadius = .1F;
    options.hierarchy.enabled = false;
    options.postProcessing.shortcutPath = false;
    options.postProcessing.smoothingSubdivisions = 0;
    const Vec3 start{1.5F, 1.5F, 1.5F}, goal{6.5F, 1.5F, 1.5F};
    auto survivingCopy = [&] {
        NavigationProviderRoutes temporary(first);
        require(temporary.find(start, goal, options).status == PathStatus::success,
                "copy lifetime fixture");
        return std::make_unique<NavigationProviderRoutes>(temporary);
    }();
    require(survivingCopy->find(start, goal, options).status == PathStatus::success,
            "copy retains topology after original context destruction");
    NavigationProviderRoutes routes(first);
    const auto old = routes.find(start, goal, options);
    NavigationProviderRoutes copy(routes);
    require(copy.source(second), "independent copy accepts next provider");
    const auto copied = copy.find(start, goal, options);
    require(copied.status == PathStatus::success && copied.path.cost > old.path.cost + 1,
            "copy repairs changed geometry");
    require(routes.find(start, goal, options).path.cost == old.path.cost
                && routes.info().expandedNodes == 0,
            "copy publication cannot mutate the original graph or solver");
    copy.clear();
    require(old.status == PathStatus::success && routes.source(second), "replacement admitted");
    const auto actual = routes.find(start, goal, options);
    const auto expected = second->findPath(start, goal, options);
    std::cout << "replacement actual=" << static_cast<int>(actual.status) << ':' << actual.path.cost
              << " expected=" << static_cast<int>(expected.status) << ':' << expected.path.cost
              << " old=" << old.path.cost << " reused=" << routes.info().reusedNodes << '\n';
    require(actual.status == PathStatus::success && expected.status == PathStatus::success
                && std::abs(actual.path.cost - expected.path.cost) < 1.e-4F
                && actual.path.cost > old.path.cost + 1 && routes.info().reusedNodes > 0,
            "equal revision replacement must repair the new geometry, not reuse the old capture");
}
void exercise(IncrementalAlgorithm algorithm, bool flow, bool reverse) {
    auto built = Volume::empty({{0, 0, 0}, {16, 10, 4}}, VolumeBuildSettings{1});
    require(static_cast<bool>(built), "volume fixture");
    auto& volume = *built.volume;
    for (int y = 0; y < 10; ++y)
        for (int z = 0; z < 4; ++z)
            if (y != 4 || z != 1)
                require(volume.setOccupied(Int3{8, y, z}, true), "wall");
    auto provider = std::make_shared<VolumeNavigationProvider>(built.volume);
    auto limits =
        NavigationIncrementalSettings{}.nodes(4096).portals(24000).expansions(4096).strategy(
            algorithm);
    NavigationProviderRoutes retained(provider, limits, flow);
    QueryOptions options;
    options.search.algorithm = SearchAlgorithm::dijkstra;
    options.search.connectivity = 6;
    options.search.allowPartial = false;
    options.traversal.agentRadius = .1F;
    options.traversal.fixedTraversalCost = 1;
    options.hierarchy.enabled = false;
    options.postProcessing.shortcutPath = false;
    options.postProcessing.smoothingSubdivisions = 0;
    NavigationEngine engine;
    NavigationRegionPolicy lod;
    lod.traversalCostScale = 3;
    lod.maximumAgentRadius = .3F;
    require(static_cast<bool>(engine.registerProvider(provider, lod)), "managed fine provider");
    auto shared = std::make_shared<NavigationDomainRoutes>(
        NavigationIncrementalSettings{limits}.fineGraph(), flow);
    const auto agent =
        engine.agent([&](auto& setup) { setup.flight().radius(.1F).incremental(shared); });
    require(agent.has_value(), "fine Engine agent");
    NavigationRequestSettings request;
    request.pathfinding = options;
    const Vec3 goal = reverse ? Vec3{1.5F, 7.5F, 1.5F} : Vec3{14.5F, 7.5F, 1.5F};
    for (const bool edited : {false, true}) {
        if (edited) {
            require(volume.setOccupied(Int3{8, 4, 1}, true), "close first passage");
            require(volume.setOccupied(Int3{8, 6, 2}, false), "open alternate passage");
        }
        for (int y = 1; y <= 8; ++y) {
            const Vec3 start{reverse ? 14.5F : 1.5F, static_cast<float>(y) + .5F, 1.5F};
            const auto expected = provider->findPath(start, goal, options);
            const auto result = retained.find(start, goal, options);
            if (result.status != PathStatus::success)
                std::cerr << result.message << '\n';
            require(expected.status == PathStatus::success && result.status == expected.status,
                    "fine retained and complete search both arrive");
            require(std::abs(expected.path.cost - result.path.cost) < 1.e-4F,
                    "fine retained objective equals full Dijkstra");
            require(result.path.points.front().position == start
                        && result.path.points.back().position == goal,
                    "retained route keeps exact endpoints");
            auto constraint = provider->captureMotionConstraint(result.path);
            require(static_cast<bool>(constraint), "matching revision retained support");
            for (std::size_t i = 1; i < result.path.points.size(); ++i)
                require(constraint->permitsSegment(result.path.points[i - 1].position,
                                                   result.path.points[i].position,
                                                   options.traversal.agentRadius),
                        "every materialized step fits the body");
            const auto started = engine.navigate(*agent, start, goal, request);
            require(static_cast<bool>(started), "Engine fine route admission");
            const auto installed = engine.route(*agent);
            require(installed && std::abs(installed->path.cost - expected.path.cost * 3.F) < 1.e-3F,
                    "managed fine route preserves LOD cost scaling");
            require(shared->providerInfo(0).nodeCount > 100,
                    "Engine incremental builder must solve the internal voxel graph");
            if (flow && y > 1)
                require(retained.info().expandedNodes == 0,
                        "shared fine field avoids fresh searches");
            if (edited && y == 1)
                require(retained.info().reusedNodes > 0, "terrain edit reuses stable fine states");
        }
    }
    auto field = retained.field(goal, options);
    require(field.info.status == PathStatus::success && field.entries.size() > 100,
            "flow field contains internal voxel states");
    for (const auto& entry : field.entries)
        require(entry.position.finite() && entry.position.x >= .5F && entry.position.x < 16
                    && entry.position.y >= .5F && entry.position.y < 10 && entry.position.z >= .5F
                    && entry.position.z < 4,
                "fine field origins are native voxel centers");
    {
        NavigationProviderRoutes copy(retained);
        require(copy.find({1.5F, 1.5F, 1.5F}, goal, options).status == PathStatus::success
                    && copy.info().expandedNodes == 0,
                "independent copied field preserves solved costs");
        copy.clear();
        require(retained.info().nodeCount == field.info.nodeCount,
                "clearing a copy preserves the original field");
    }
    require(retained.source(std::make_shared<VolumeNavigationProvider>(volume.immutableSnapshot())),
            "next provider publication can replace the source");
    require(retained.find({1.5F, 1.5F, 1.5F}, goal, options).status == PathStatus::success
                && retained.info().reusedNodes > 0,
            "source replacement repairs the old fine values");
    require(!retained.source(nullptr), "invalid source does not replace the retained provider");
    options.execution.cancellationFlag = std::make_shared<std::atomic_bool>(true);
    require(retained.find({1.5F, 1.5F, 1.5F}, goal, options).status == PathStatus::cancelled,
            "cancelled fine query publishes no path");
    options.execution.cancellationFlag.reset();
    auto tight = limits;
    tight.nodes(8);
    NavigationProviderRoutes refused(provider, tight);
    require(refused.find({1.5F, 1.5F, 1.5F}, goal, options).status == PathStatus::budgetExceeded,
            "enumeration budget checked before building graph");
    auto bounded = limits;
    bounded.expansions(1);
    NavigationProviderRoutes retry(provider, bounded, flow);
    auto result = retry.find({1.5F, 1.5F, 1.5F}, goal, options);
    require(result.status == PathStatus::budgetExceeded,
            "first bounded repair refuses unfinished work");
    {
        NavigationProviderRoutes copy(retry);
        auto copied = copy.find({1.5F, 1.5F, 1.5F}, goal, options);
        std::size_t steps{};
        while (copied.status == PathStatus::budgetExceeded && steps++ < 2048)
            copied = copy.find({1.5F, 1.5F, 1.5F}, goal, options);
        require(copied.status == PathStatus::success
                    && retry.info().status == PathStatus::budgetExceeded,
                "copy retains pending repair without advancing the original frontier");
    }
    std::size_t calls{1};
    while (result.status == PathStatus::budgetExceeded && calls++ < 2048)
        result = retry.find({1.5F, 1.5F, 1.5F}, goal, options);
    require(result.status == PathStatus::success, "bounded repairs retain progress");
    options.policies.queryFilter = std::make_shared<ClosedGate>();
    const Vec3 crossStart = reverse ? Vec3{14.5F, 1.5F, 1.5F} : Vec3{1.5F, 1.5F, 1.5F};
    require(retained.find(crossStart, goal, options).status == PathStatus::noPath,
            "new filter must invalidate old reachable costs");
    options.policies.queryFilter = std::make_shared<NavigationAllowAllQueryFilter>();
    require(retained.find(crossStart, goal, options).status == PathStatus::success,
            "replacement policy reopens graph");
    options.policies.queryFilter.reset();
    options.execution.memoryBudget = std::make_shared<RetainedMemoryBudget>(1);
    retained.clear();
    require(retained.find(crossStart, goal, options).status == PathStatus::budgetExceeded,
            "fine capture honours scratch admission");
    require(options.execution.memoryBudget->used() == 0, "failed capture releases allocations");
    options.execution.memoryBudget = std::make_shared<RetainedMemoryBudget>(4 * 1024 * 1024);
    require(retained.find(crossStart, goal, options).status == PathStatus::success,
            "memory refusal can be retried with an admitted budget");
    require(options.execution.memoryBudget->used() > 0, "captured fine buffers remain charged");
    const auto originalBytes = options.execution.memoryBudget->used();
    {
        NavigationProviderRoutes copy(retained);
        require(options.execution.memoryBudget->used() > originalBytes,
                "independent solver copy is charged to the same retained budget");
        const auto changedGoal = copy.find(goal, crossStart, options);
        require(changedGoal.status == PathStatus::success,
                "copied context supports an independent destination");
        const auto mutableBound = 65536 + 128 * copy.info().nodeCount;
        const auto additional = options.execution.memoryBudget->used() - originalBytes;
        std::cout << "retarget bytes=" << additional << " bound=" << mutableBound << '\n';
        require(additional <= mutableBound,
                "changing destination must retain shared edges and only allocate node state");
        const auto referenceReverse = provider->findPath(goal, crossStart, options);
        require(referenceReverse.status == PathStatus::success
                    && std::abs(referenceReverse.path.cost - changedGoal.path.cost) < 1.e-4F,
                "retargeted costs agree with an independent fresh search");
        require(retained.find(crossStart, goal, options).status == PathStatus::success
                    && retained.info().expandedNodes == 0,
                "changing a copy destination preserves the original solved costs");
        copy.clear();
        require(options.execution.memoryBudget->used() == originalBytes,
                "copy clear releases only its mutable search storage");
    }
    {
        auto exhausted = options.execution.memoryBudget->tryReserve(
            options.execution.memoryBudget->maximum() - originalBytes);
        require(exhausted.has_value(), "reserve remaining ledger capacity");
        bool refusedCopy{};
        try {
            NavigationProviderRoutes copy(retained);
            copy.clear();
        } catch (const foundation_detail::MemoryBudgetExceeded&) {
            refusedCopy = true;
        }
        require(refusedCopy, "copy refuses an exhausted retained ledger");
    }
    require(options.execution.memoryBudget->used() == originalBytes,
            "failed copy restores the ledger and source storage");
    auto refusedOptions = options;
    refusedOptions.execution.memoryBudget = std::make_shared<RetainedMemoryBudget>(1);
    require(retained.find(crossStart, goal, refusedOptions).status == PathStatus::budgetExceeded,
            "a different query ledger must not reuse uncharged cached storage");
    require(refusedOptions.execution.memoryBudget->used() == 0
                && options.execution.memoryBudget->used() == originalBytes,
            "failed ledger migration preserves existing charges");
    require(retained.find(crossStart, goal, options).status == PathStatus::success,
            "original ledger remains queryable after refused migration");
    for (const auto capacity :
         {originalBytes / 2, originalBytes - 1, originalBytes, originalBytes * 2}) {
        auto migrating = options;
        migrating.execution.memoryBudget = std::make_shared<RetainedMemoryBudget>(capacity);
        {
            NavigationProviderRoutes copy(retained);
            const auto status = copy.find(crossStart, goal, migrating).status;
            require(status == PathStatus::success || status == PathStatus::budgetExceeded,
                    "partial admission returns a bounded refusal or a complete route");
            if (status == PathStatus::budgetExceeded)
                require(copy.find(crossStart, goal, options).status == PathStatus::success,
                        "late admission failure preserves the former graph and solver");
        }
        require(migrating.execution.memoryBudget->used() == 0
                    && options.execution.memoryBudget->used() == originalBytes,
                "partial graph/solver admission leaks no budget charge");
    }
    retained.clear();
    require(options.execution.memoryBudget->used() == 0, "clear releases captured fine buffers");
    {
        NavigationProviderRoutes configured(
            provider,
            NavigationIncrementalSettings{limits}.memory(options.execution.memoryBudget),
            flow);
        auto implicit = options;
        implicit.execution.memoryBudget.reset();
        require(configured.find(crossStart, goal, implicit).status == PathStatus::success
                    && options.execution.memoryBudget->used() > 0,
                "fluent service ledger applies without a query ledger");
        require(configured.find(crossStart, goal, refusedOptions).status
                    == PathStatus::invalidRequest,
                "conflicting service and query ledgers are explicitly rejected");
    }
    require(options.execution.memoryBudget->used() == 0, "service destruction releases its ledger");
    options.execution.deadline = std::chrono::steady_clock::now();
    require(retained.find(crossStart, goal, options).status == PathStatus::timedOut,
            "expired deadline cannot publish a path");
    std::cout << "strategy=" << static_cast<unsigned>(algorithm) << " flow=" << flow
              << " reverse=" << reverse << " nodes=" << field.entries.size() << '\n';
}
} // namespace
int main() {
    try {
        replacementWithSameRevision();
        for (const auto algorithm :
             {IncrementalAlgorithm::reverseLpa, IncrementalAlgorithm::dStarLite})
            for (const bool flow : {false, true})
                for (const bool reverse : {false, true})
                    exercise(algorithm, flow, reverse);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

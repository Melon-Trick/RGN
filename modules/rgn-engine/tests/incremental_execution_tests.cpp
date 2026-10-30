#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/navigation/foundation/navigation_topology.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>
#include <rgn/planning/incremental/route_execution.h>
#include <rgn/world/topology/navigation_connectivity_graph.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <new>
#include <span>
#include <stdexcept>
#include <vector>

#include "allocation_failure.h"

namespace {
using namespace rgn;
using incremental_detail::RouteExecution;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
void allocationObservationContract() {
    std::size_t observations{};
    const auto observe = [](void* context) noexcept { ++*static_cast<std::size_t*>(context); };
    const auto allocate = [] {
        // Explicit operator calls keep this observation independent of new-expression elision.
        void* storage = ::operator new(1);
        ::operator delete(storage);
    };
    allocation_failure::observeNext(observe, &observations);
    allocate();
    allocate();
    const bool injected = allocation_failure::disarm();
    require(observations == 1 && !injected, "observation is successful and one-shot");
    allocation_failure::observeNext(observe, &observations);
    static_cast<void>(allocation_failure::disarm());
    allocate();
    require(observations == 1, "disarm retires borrowed observation context");
    allocation_failure::observeNext(observe, &observations);
    allocation_failure::arm(0);
    bool refused{};
    try {
        allocate();
    } catch (const std::bad_alloc&) {
        refused = true;
    }
    const bool fault = allocation_failure::disarm();
    allocate();
    require(refused && fault && observations == 1, "fault injection replaces observation");
    allocation_failure::armPersistent();
    allocation_failure::observeNext(observe, &observations);
    allocate();
    const bool oldFault = allocation_failure::disarm();
    require(observations == 2 && !oldFault, "observation replaces persistent failure state");
}
struct Fixture {
    static constexpr std::size_t count = 8;
    std::shared_ptr<RetainedMemoryBudget> budget{
        std::make_shared<RetainedMemoryBudget>(2 * 1024 * 1024)};
    std::shared_ptr<std::atomic_bool> signal{std::make_shared<std::atomic_bool>(false)};
    std::shared_ptr<NavigationConnectivityGraph> graph{
        std::make_shared<NavigationConnectivityGraph>()};
    std::vector<NavigationConnectivityNode> nodes;
    std::vector<NavigationPortal> edges;
    QueryControl execution;
    explicit Fixture() {
        nodes.reserve(count);
        edges.reserve(count - 1);
        for (std::size_t i = 0; i < count; ++i) {
            const Vec3 p{static_cast<float>(i), 0, 0};
            nodes.push_back({i + 1, {p, p}});
            if (i + 1 < count)
                edges.push_back({i + 1, i + 2, p, {static_cast<float>(i + 1), 0, 0}, 1, 0});
        }
        require(graph->rebuild(nodes, edges, ConnectivityCostMode::explicitCost), "fixture graph");
        execution.cancellationFlag = signal;
        execution.memoryBudget = budget;
    }
    NavigationIncrementalSettings settings(IncrementalAlgorithm algorithm) const {
        NavigationIncrementalSettings result;
        result.strategy(algorithm)
            .nodes(count)
            .portals(count)
            .expansions(count * count)
            .memory(budget);
        return result;
    }
    void cancelOnAllocation() noexcept {
        allocation_failure::observeNext(
            [](void* data) noexcept { static_cast<std::atomic_bool*>(data)->store(true); },
            signal.get());
    }
};
void boundaries(IncrementalAlgorithm algorithm) {
    Fixture f;
    NavigationIncrementalRoutes routes(f.graph, f.settings(algorithm));
    require(routes.refresh(Fixture::count) == PathStatus::success, "legacy refresh unchanged");
    const auto original = routes.find(1);
    const auto controlled = RouteExecution::find(routes, 1, f.execution);
    require(original.info.status == PathStatus::success
                && controlled.route.nodes == original.route.nodes
                && controlled.route.estimatedCost == 7,
            "controlled route matches directed-chain oracle");
    f.signal->store(true);
    f.execution.deadline = std::chrono::steady_clock::now();
    const auto cancelled = RouteExecution::find(routes, 1, f.execution);
    require(cancelled.info.status == PathStatus::cancelled && cancelled.route.nodes.empty(),
            "cancellation precedes deadline even on a cached route");
    f.execution.cancellationFlag.reset();
    f.execution.runtimeCancellationFlags = {nullptr, f.signal};
    const auto runtimeCancelled = RouteExecution::field(routes, f.execution);
    require(runtimeCancelled.info.status == PathStatus::cancelled
                && runtimeCancelled.entries.empty(),
            "borrowed runtime flags also precede an expired deadline");
    f.signal->store(false);
    const auto expired = RouteExecution::field(routes, f.execution);
    require(expired.info.status == PathStatus::timedOut && expired.entries.empty(),
            "expired deadline publishes no field prefix");
    f.execution.deadline = std::chrono::steady_clock::time_point::max();
    auto alien = f.execution;
    alien.memoryBudget = std::make_shared<RetainedMemoryBudget>(1024);
    require(RouteExecution::find(routes, 1, alien).info.status == PathStatus::invalidRequest
                && alien.memoryBudget->used() == 0,
            "distinct incoming ledger cannot be bypassed");
    require(RouteExecution::find(routes, 1, f.execution).route.nodes == original.route.nodes,
            "boundary refusals leave a reusable valid routing context");
}
void routeOutputBuffers(IncrementalAlgorithm algorithm) {
    Fixture f;
    NavigationIncrementalRoutes routes(f.graph, f.settings(algorithm));
    require(routes.refresh(Fixture::count) == PathStatus::success, "buffer route goal");
    std::array<NavigationTopologyNodeId, Fixture::count> buffer{};
    const auto output = RouteExecution::writeNodes(routes, 1, buffer, f.execution);
    const auto legacy = routes.find(1);
    require(output.info.status == PathStatus::success && output.written == buffer.size()
                && legacy.info.status == PathStatus::success
                && legacy.route.nodes.size() == buffer.size()
                && output.estimatedCost == legacy.route.estimatedCost
                && std::equal(buffer.begin(), buffer.end(), legacy.route.nodes.begin()),
            "private buffered reconstruction shares the facade's route/cost");
    allocation_failure::armPersistent();
    const auto cached = RouteExecution::writeNodes(routes, 1, buffer, f.execution);
    const bool injected = allocation_failure::disarm();
    require(cached.info.status == PathStatus::success && cached.written == buffer.size()
                && !injected,
            "cached buffered output admits no owning payload or control copy");
    const auto shortOutput =
        RouteExecution::writeNodes(routes, 1, std::span(buffer).first(2), f.execution);
    require(shortOutput.info.status == PathStatus::budgetExceeded && shortOutput.written == 0,
            "private scratch never exposes a logical partial route");
    const auto same = RouteExecution::writeNodes(routes, Fixture::count, buffer, f.execution);
    require(same.info.status == PathStatus::success && same.written == 1
                && buffer[0] == Fixture::count,
            "source-at-goal needs one node and no portal");
    f.signal->store(true);
    const auto cancelled = RouteExecution::writeNodes(routes, 1, buffer, f.execution);
    require(cancelled.info.status == PathStatus::cancelled && cancelled.written == 0,
            "buffered reconstruction preserves execution refusal");
}
void refreshAndPublication(IncrementalAlgorithm algorithm) {
    Fixture f;
    NavigationIncrementalRoutes routes(f.graph, f.settings(algorithm));
    require(routes.refresh(Fixture::count) == PathStatus::success, "initial goal admitted");
    const auto used = f.budget->used();
    f.cancelOnAllocation();
    const auto changed = RouteExecution::refresh(routes, Fixture::count - 1, f.execution);
    static_cast<void>(allocation_failure::disarm());
    require(f.signal->load() && changed == PathStatus::cancelled
                && routes.info().goal == Fixture::count && f.budget->used() == used,
            "interrupted refresh retires its private candidate and preserves prior goal/storage");
    f.signal->store(false);
    require(RouteExecution::refresh(routes, Fixture::count - 1, f.execution) == PathStatus::success,
            "refresh can resume after cancellation");
    require(routes.flowField().info.status == PathStatus::success,
            "complete costs before output test");
    f.cancelOnAllocation();
    const auto field = RouteExecution::field(routes, f.execution);
    static_cast<void>(allocation_failure::disarm());
    require(f.signal->load() && field.info.status == PathStatus::cancelled && field.entries.empty(),
            "cancellation during output allocation never exposes a partial field");
    f.signal->store(false);
    require(RouteExecution::field(routes, f.execution).entries.size() == Fixture::count,
            "completed costs remain available after an output interruption");
    f.edges.front().traversalCost = 2;
    require(f.graph->rebuild(f.nodes, f.edges, ConnectivityCostMode::explicitCost),
            "new graph generation");
    const auto stale = RouteExecution::find(routes, 1, f.execution);
    require(stale.info.status == PathStatus::staleVolume && stale.route.nodes.empty(),
            "execution control does not bypass graph-generation refusal");
}
} // namespace
int main() {
    try {
        allocationObservationContract();
        for (const auto algorithm : {IncrementalAlgorithm::reverseLpa,
                                     IncrementalAlgorithm::dStarLite,
                                     IncrementalAlgorithm::batchBellmanFord}) {
            boundaries(algorithm);
            refreshAndPublication(algorithm);
            routeOutputBuffers(algorithm);
        }
        std::cout << "incremental execution contracts: three CPU families passed\n";
    } catch (const std::exception& error) {
        static_cast<void>(allocation_failure::disarm());
        std::cerr << error.what() << '\n';
        return 1;
    }
}

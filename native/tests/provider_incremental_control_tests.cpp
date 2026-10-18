#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_topology.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/i_navigation_provider.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>
#include <rgn/planning/incremental/navigation_provider_graph.h>
#include <rgn/planning/incremental/navigation_provider_routes.h>
#include <rgn/world/topology/navigation_connectivity_graph.h>

#include <atomic>
#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include "allocation_failure.h"

namespace {
using namespace rgn;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct CancellationProbe {
    std::shared_ptr<RetainedMemoryBudget> budget{
        std::make_shared<RetainedMemoryBudget>(2 * 1024 * 1024)};
    std::shared_ptr<std::atomic_bool> signal{std::make_shared<std::atomic_bool>(false)};
    std::size_t observations{};
    void arm() noexcept {
        // Isolated allocation observation, not a timing race or production test hook.
        // The first batch scratch allocation requests cancellation before its loop.
        allocation_failure::observeNext(
            [](void* data) noexcept {
                auto& probe = *static_cast<CancellationProbe*>(data);
                ++probe.observations;
                probe.signal->store(true);
            },
            this);
    }
};
class ChainGraph final : public NavigationProviderGraph {
public:
    ChainGraph(std::size_t count, std::shared_ptr<CancellationProbe> budget)
        : count_(count), budget_(std::move(budget)) {
        nodes_.reserve(count);
        edges_.reserve(count - 1);
        for (std::size_t i = 0; i < count; ++i) {
            const Vec3 position{static_cast<float>(i), 0, 0};
            nodes_.push_back({i + 1, {position, position}});
            if (i + 1 < count)
                edges_.push_back({i + 1, i + 2, position, {static_cast<float>(i + 1), 0, 0}, 1, 0});
        }
    }
    std::span<const NavigationConnectivityNode> nodes() const noexcept override {
        return nodes_;
    }
    std::span<const NavigationPortal> portals() const noexcept override {
        return edges_;
    }
    std::optional<NavigationTopologyNodeId> project(Vec3 position,
                                                    const QueryOptions&) const override {
        // The second goal projection follows capture and the initial retained refresh.
        // No later owner-stage allocation should precede the batch scratch admission.
        if (++projections_ == 2)
            budget_->arm();
        if (position == Vec3{})
            return 1;
        if (position == Vec3{static_cast<float>(count_ - 1), 0, 0})
            return count_;
        return std::nullopt;
    }
    PathResult materialize(Vec3,
                           Vec3,
                           const NavigationRoute& route,
                           std::size_t expanded,
                           const QueryOptions&) const override {
        Path path;
        path.expandedNodes = expanded;
        path.points.reserve(route.nodes.size());
        for (const auto node : route.nodes)
            path.points.push_back({{static_cast<float>(node - 1), 0, 0}});
        return {PathStatus::success, std::move(path), {}};
    }

private:
    std::size_t count_;
    std::shared_ptr<CancellationProbe> budget_;
    mutable std::size_t projections_{};
    std::vector<NavigationConnectivityNode> nodes_;
    std::vector<NavigationPortal> edges_;
};
class ChainProvider final : public INavigationProvider {
public:
    ChainProvider(std::size_t count, std::shared_ptr<CancellationProbe> budget)
        : count_(count), graph_(std::make_shared<ChainGraph>(count, std::move(budget))) {}
    NavDomain domain() const noexcept override {
        return navigation_domains::ground;
    }
    bool valid() const noexcept override {
        return true;
    }
    Aabb bounds() const noexcept override {
        return {{0, 0, 0}, {static_cast<float>(count_), 1, 1}};
    }
    PathResult findPath(Vec3, Vec3, const QueryOptions&) const override {
        return {PathStatus::invalidRequest, {}, "fine graph fixture only"};
    }
    NavigationProviderGraphCapture
    captureRoutingGraph(const QueryOptions&, const NavigationIncrementalSettings&) const override {
        return {PathStatus::success, graph_, {}};
    }

private:
    std::size_t count_;
    std::shared_ptr<const ChainGraph> graph_;
};
void cancelDuringBatch(std::size_t count, bool viaFind) {
    auto budget = std::make_shared<CancellationProbe>();
    auto provider = std::make_shared<ChainProvider>(count, budget);
    NavigationIncrementalSettings settings;
    settings.fineGraph()
        .strategy(IncrementalAlgorithm::batchBellmanFord)
        .nodes(count)
        .portals(count)
        .expansions(count * count)
        .memory(budget->budget);
    NavigationProviderRoutes routes(provider, settings, true);
    QueryOptions options;
    options.search.allowPartial = false;
    options.execution.cancellationFlag = budget->signal;
    const Vec3 goal{static_cast<float>(count - 1), 0, 0};
    if (viaFind) {
        const auto result = routes.find({}, goal, options);
        static_cast<void>(allocation_failure::disarm());
        std::cout << "find status=" << static_cast<unsigned>(result.status)
                  << " points=" << result.path.points.size() << " message=" << result.message
                  << " observations=" << budget->observations << '\n';
        require(result.status == PathStatus::cancelled && result.path.points.empty(),
                "interrupted retained route publishes no prefix");
    } else {
        const auto result = routes.field(goal, options);
        static_cast<void>(allocation_failure::disarm());
        std::cout << "field status=" << static_cast<unsigned>(result.info.status)
                  << " entries=" << result.entries.size()
                  << " observations=" << budget->observations
                  << " signalled=" << budget->signal->load() << '\n';
        require(result.info.status == PathStatus::cancelled && result.entries.empty(),
                "interrupted retained field publishes no prefix");
    }
    const auto stopped = routes.info();
    std::cout << "chain=" << count << " find=" << viaFind << " expanded=" << stopped.expandedNodes
              << " full=" << count * count << " queued=" << stopped.queuedNodes << '\n';
    require(budget->observations == 1, "cancellation arose inside the first scratch allocation");
    require(stopped.expandedNodes < count * count && stopped.queuedNodes != 0,
            "cancellation stops search, rather than rejecting an already completed field");
    budget->signal->store(false);
    const auto resumed = routes.field(goal, options);
    require(resumed.info.status == PathStatus::success && resumed.entries.size() == count
                && resumed.info.expandedNodes > 0,
            "cancelled retained work resumes through the same public context");
    for (std::size_t i = 0; i < count; ++i)
        require(resumed.entries[i].reachable
                    && resumed.entries[i].cost == static_cast<double>(count - i - 1),
                "resumed field equals the independent directed-chain cost oracle");
}
} // namespace
int main() {
    try {
        for (const auto count : {8U, 32U})
            for (const bool viaFind : {false, true})
                cancelDuringBatch(count, viaFind);
        std::cout << "provider cooperative control regressions passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

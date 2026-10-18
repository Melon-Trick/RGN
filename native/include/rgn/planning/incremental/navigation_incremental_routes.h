#pragma once
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/navigation/configuration/navigation_defaults.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/incremental/navigation_compute_backend.h>
#include <rgn/world/topology/navigation_connectivity_graph.h>

#include <memory>

namespace rgn {
namespace incremental_detail {
struct RouteExecution;
}
enum class IncrementalAlgorithm : std::uint32_t {
    reverseLpa,
    dStarLite,
    /// Complete parallel relaxation field; edits restart costs rather than LPA*/D* repair.
    batchBellmanFord
};
struct NavigationIncrementalSettings {
    std::size_t maximumNodes{configuration::defaults::pathfinding::incremental::maximumNodes};
    std::size_t maximumPortals{configuration::defaults::pathfinding::incremental::maximumPortals};
    std::size_t maximumExpansions{
        configuration::defaults::pathfinding::incremental::maximumExpansions};
    IncrementalAlgorithm algorithm{static_cast<IncrementalAlgorithm>(
        configuration::defaults::pathfinding::incremental::algorithm)};
    bool useFineGraph{configuration::defaults::pathfinding::incremental::fineGraph};
    /// Optional ledger for retained graph/search storage. A query may supply the same ledger;
    /// distinct service and query ledgers are rejected rather than bypassing either limit.
    std::shared_ptr<RetainedMemoryBudget> memoryBudget;
    NavigationComputeBackend computeBackend{static_cast<NavigationComputeBackend>(
        configuration::defaults::pathfinding::incremental::computeBackend)};
    NavigationIncrementalSettings& compute(NavigationComputeBackend value) noexcept {
        computeBackend = value;
        return *this;
    }
    NavigationIncrementalSettings& memory(std::shared_ptr<RetainedMemoryBudget> value) noexcept {
        memoryBudget = std::move(value);
        return *this;
    }
    NavigationIncrementalSettings& fineGraph(bool value = true) noexcept {
        useFineGraph = value;
        return *this;
    }
    NavigationIncrementalSettings& strategy(IncrementalAlgorithm value) noexcept {
        algorithm = value;
        return *this;
    }
    NavigationIncrementalSettings& nodes(std::size_t value) noexcept {
        maximumNodes = value;
        return *this;
    }
    NavigationIncrementalSettings& portals(std::size_t value) noexcept {
        maximumPortals = value;
        return *this;
    }
    NavigationIncrementalSettings& expansions(std::size_t value) noexcept {
        maximumExpansions = value;
        return *this;
    }
    bool operator==(const NavigationIncrementalSettings&) const noexcept = default;
    [[nodiscard]] bool valid() const noexcept;
    /// Throws NavigationComputeNotSupported for unsupported algorithm/backend combinations.
    void requireSupportedCompute() const;
};
struct NavigationIncrementalInfo {
    PathStatus status{PathStatus::invalidRequest};
    std::uint64_t generation{}, goal{};
    std::size_t nodeCount{}, portalCount{}, expandedNodes{}, reusedNodes{}, queuedNodes{};
};
struct NavigationFlowEntry {
    NavigationTopologyNodeId node{}, next{};
    double cost{};
    Vec3 direction{};
    bool reachable{};
    /// Index in the captured graph's portal array; maximum uint64 when absent.
    std::uint64_t portalIndex{};
    /// World-space origin used to compute direction; geometry hint, not support certification.
    Vec3 position{};
};
struct NavigationFlowField {
    NavigationIncrementalInfo info;
    std::vector<NavigationFlowEntry> entries;
};
struct NavigationIncrementalResult {
    NavigationIncrementalInfo info;
    NavigationRoute route;
};
/// LPA*, D* Lite or complete batch Bellman-Ford cost-to-go fields.
/// Coarse connectivity only: routes/directions require fine pathfinding and body validation.
/// Calls are serialized. Refresh admits one bounded snapshot before changing retained state.
class NavigationIncrementalRoutes final {
public:
    explicit NavigationIncrementalRoutes(std::shared_ptr<const NavigationConnectivityGraph> graph,
                                         const NavigationIncrementalSettings& settings = {});
    ~NavigationIncrementalRoutes();
    NavigationIncrementalRoutes(const NavigationIncrementalRoutes&) = delete;
    NavigationIncrementalRoutes& operator=(const NavigationIncrementalRoutes&) = delete;
    NavigationIncrementalRoutes(NavigationIncrementalRoutes&&) = delete;
    NavigationIncrementalRoutes& operator=(NavigationIncrementalRoutes&&) = delete;
    /// Incremental modes reuse stable IDs; batch fields restart after edits. Scans O(V+E).
    [[nodiscard]] PathStatus refresh(NavigationTopologyNodeId goal);
    /// Repairs until this source is consistent. D* Lite moves its heuristic root to this source.
    /// Budget refusal retains work for the next call, including lazy queue-key repairs.
    [[nodiscard]] NavigationIncrementalResult find(NavigationTopologyNodeId start);
    /// Repairs all reachable nodes. Refused calls publish no partial field.
    [[nodiscard]] NavigationFlowField flowField();
    [[nodiscard]] NavigationIncrementalInfo info() const;

private:
    friend class NavigationProviderRoutes;
    friend struct incremental_detail::RouteExecution;
    // Only the owning provider context may rebind a copied solver to its exact graph copy.
    NavigationIncrementalRoutes(const NavigationIncrementalRoutes& other,
                                std::shared_ptr<const NavigationConnectivityGraph> graph);
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace rgn

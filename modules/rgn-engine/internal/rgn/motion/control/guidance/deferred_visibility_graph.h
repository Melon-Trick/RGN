#pragma once

#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/navigation/foundation/distance.h>
#include <rgn/planning/incremental/compute/batch_types.h>
#include <rgn/planning/incremental/route_state_kernel.h>
#include <rgn/world/topology/navigation_connectivity_graph.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <ranges>
#include <span>
#include <stdexcept>

namespace rgn::guidance_detail {
/// Query-local, symmetric visibility representation implementing RouteGraphView.
/// Nodes and their distinct IDs/finite positions remain borrowed and stable until
/// the graph and its search state retire. Unchecked edges are optimistic, never
/// a geometric certificate. Only the owner may resolve an unchecked pair between
/// repair calls; after rejecting a pair it updates BOTH endpoint predecessors.
/// Resolution is final for this immutable observation; no callback is retained.
/// Directed edge identity is from*V+to, so adjacency ties use ascending neighbor
/// index. One byte per unordered pair records unknown/permitted/rejected; costs
/// are computed from the same binary32 distance as the materialized proposer.
class DeferredVisibilityGraph final {
public:
    enum class Visibility : std::uint8_t {
        unknown,
        permitted,
        rejected
    };
    template <class Check>
    DeferredVisibilityGraph(std::span<const NavigationConnectivityNode> nodes,
                            const RetainedMemoryBudget* budget,
                            std::size_t maximumPortals,
                            Check check)
        : nodes_(nodes), visibility_(foundation_detail::SharedBudgetAllocator<Visibility>(budget)),
          maximumPortals_(maximumPortals) {
        const auto n = nodes_.size();
        if (n && n > std::numeric_limits<std::size_t>::max() / n)
            throw std::length_error("visibility edge identity overflow");
        // V nodes: O(V^2) cheap distance calculations/check calls, O(V^2) bytes
        // for unordered visibility, O(1) temporary storage; no O(E) portal/cost
        // or adjacency arrays. Costs/heuristic are immutable during repair.
        // The minimum includes unknown edges, so later deletions cannot make
        // the existing heuristic inadmissible. Allocation, check callbacks and
        // reclamation retain separate costs. Evidence: ground-deferred-visibility-20261020.
        double scale = 1.0;
        for (std::size_t b = 1; b < n; ++b)
            for (std::size_t a = 0; a < b; ++a) {
                check();
                const auto cost = distance(nodes_[a].bounds.min, nodes_[b].bounds.min);
                if (!std::isfinite(cost))
                    throw std::length_error("unrepresentable visibility edge cost");
                const auto separation =
                    geometry_detail::distanceDouble(nodes_[a].bounds.min, nodes_[b].bounds.min);
                if (separation > 0)
                    scale = std::min(scale, static_cast<double>(cost) / separation);
            }
        distanceScale_ = geometry_detail::floatCostDistanceScale(scale);
        visibility_.resize(n ? n * (n - 1) / 2 : 0, Visibility::unknown);
    }
    [[nodiscard]] std::uint64_t nodeId(std::size_t node) const noexcept {
        return nodes_[node].id;
    }
    [[nodiscard]] double heuristic(std::size_t from, std::size_t to) const noexcept {
        return distanceScale_
               * geometry_detail::distanceDouble(nodes_[from].bounds.min, nodes_[to].bounds.min);
    }
    [[nodiscard]] compute_detail::Edge edge(std::size_t index) const noexcept {
        const auto n = nodes_.size(), from = index / n, to = index % n;
        return {from,
                to,
                static_cast<double>(distance(nodes_[from].bounds.min, nodes_[to].bounds.min))};
    }
    [[nodiscard]] Visibility visibility(std::size_t a, std::size_t b) const noexcept {
        return visibility_[pairIndex(a, b)];
    }
    void resolve(std::size_t a, std::size_t b, bool permitted) {
        auto& value = visibility_[pairIndex(a, b)];
        if (value != Visibility::unknown)
            return;
        if (permitted) {
            if (certifiedArcs_ > maximumPortals_ || maximumPortals_ - certifiedArcs_ < 2)
                throw std::length_error("certified visibility portal limit");
            certifiedArcs_ += 2;
        }
        value = permitted ? Visibility::permitted : Visibility::rejected;
    }
    [[nodiscard]] auto outgoingEdges(std::size_t node) const noexcept {
        return std::views::iota(std::size_t{}, nodes_.size())
               | std::views::filter([this, node](std::size_t other) noexcept {
                     return other != node && visibility(node, other) != Visibility::rejected;
                 })
               | std::views::transform([this, node](std::size_t other) noexcept {
                     return node * nodes_.size() + other;
                 });
    }
    [[nodiscard]] auto incomingEdges(std::size_t node) const noexcept {
        return std::views::iota(std::size_t{}, nodes_.size())
               | std::views::filter([this, node](std::size_t other) noexcept {
                     return other != node && visibility(node, other) != Visibility::rejected;
                 })
               | std::views::transform([this, node](std::size_t other) noexcept {
                     return other * nodes_.size() + node;
                 });
    }

private:
    [[nodiscard]] static std::size_t pairIndex(std::size_t a, std::size_t b) noexcept {
        if (a > b)
            std::swap(a, b);
        return b * (b - 1) / 2 + a;
    }
    std::span<const NavigationConnectivityNode> nodes_;
    foundation_detail::SharedBudgetVector<Visibility> visibility_;
    std::size_t maximumPortals_, certifiedArcs_{};
    double distanceScale_{};
};
static_assert(incremental_detail::RouteGraphView<DeferredVisibilityGraph>);
} // namespace rgn::guidance_detail

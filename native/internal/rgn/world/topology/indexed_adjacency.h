#pragma once

#include <rgn/framework/memory/shared_budget_allocator.h>

#include <concepts>
#include <cstddef>
#include <limits>
#include <span>
#include <stdexcept>
#include <utility>

namespace rgn::connectivity_detail {

/// Pure endpoint projection over one immutable edge array. Repeated calls for
/// an edge return the same node index; no allocation, mutation or host callback.
template <typename Endpoint, typename Edge>
concept IndexedEndpoint = requires(const Endpoint& endpoint, const Edge& edge) {
    { endpoint(edge) } noexcept -> std::same_as<std::size_t>;
};

/// Owned immutable adjacency of a stable indexed edge array. Each node's view
/// lists its incident edge indices in ascending original array order, including
/// duplicates and self edges. Views borrow storage until its owner is moved or
/// destroyed. One flat buffer replaces per-node allocation; its full capacity
/// use the existing retained ledger, with no cached generation or hidden limit.
/// Move construction and successful non-self assignment leave source.size() == 0.
/// Cross-ledger assignment may allocate/throw; failed admission keeps both owners.
/// Self assignment preserves the views and ledger; source capacity can stay retained.
class IndexedAdjacency final {
public:
    explicit IndexedAdjacency(const RetainedMemoryBudget* budget = nullptr)
        : storage_(foundation_detail::SharedBudgetAllocator<std::size_t>(budget)) {}
    ~IndexedAdjacency() = default;
    IndexedAdjacency(const IndexedAdjacency&) = delete;
    IndexedAdjacency& operator=(const IndexedAdjacency&) = delete;
    IndexedAdjacency(IndexedAdjacency&& other) noexcept
        : nodeCount_(std::exchange(other.nodeCount_, 0)), storage_(std::move(other.storage_)) {}
    // Successful non-self moves leave zero source nodes; a source vector may
    // still retain capacity/charges. Equal-ledger transfer is O(1); for K stored
    // offsets/indices, unequal-ledger assignment can copy O(K) data and admit
    // O(K) destination storage while its old buffer is live. Allocation and
    // reclamation keep their costs. Admission failure preserves both graphs.
    // Keep this potentially throwing: distinct allocators cannot transfer a
    // rejected destination charge by promising noexcept and terminating instead.
    IndexedAdjacency& operator=(IndexedAdjacency&& other) noexcept(false) {
        if (this != &other) {
            storage_ = std::move(other.storage_);
            nodeCount_ = std::exchange(other.nodeCount_, 0);
        }
        return *this;
    }

    /// Node indices must be below nodeCount; invalid projections throw and
    /// release all partial storage. Admission failure uses MemoryBudgetExceeded.
    template <typename Edge, IndexedEndpoint<Edge> Endpoint>
    [[nodiscard]] static IndexedAdjacency build(std::size_t nodeCount,
                                                std::span<const Edge> edges,
                                                const Endpoint& endpoint,
                                                const RetainedMemoryBudget* budget = nullptr) {
        if (nodeCount == std::numeric_limits<std::size_t>::max()
            || edges.size() > std::numeric_limits<std::size_t>::max() - nodeCount - 1)
            throw std::length_error("adjacency node offsets overflow");
        IndexedAdjacency result(budget);
        result.nodeCount_ = nodeCount;
        if (nodeCount == 0 && edges.empty())
            return result;
        result.storage_.resize(nodeCount + 1 + edges.size());
        auto offsets = std::span<std::size_t>(result.storage_).first(nodeCount + 1);
        auto indices = std::span<std::size_t>(result.storage_).subspan(nodeCount + 1);
        for (const auto& edge : edges) {
            const auto node = endpoint(edge);
            if (node >= nodeCount)
                throw std::out_of_range("adjacency endpoint outside nodes");
            ++offsets[node + 1];
        }
        for (std::size_t node = 1; node <= nodeCount; ++node)
            offsets[node] += offsets[node - 1];
        for (std::size_t edge = 0; edge < edges.size(); ++edge)
            indices[offsets[endpoint(edges[edge])]++] = edge;
        // Fill cursors now contain each row's end. Shift them back to restore
        // the immutable row starts, without allocating another cursor buffer.
        for (std::size_t node = nodeCount; node > 0; --node)
            offsets[node] = offsets[node - 1];
        offsets[0] = 0;
        return result;
    }

    [[nodiscard]] std::size_t size() const noexcept {
        return nodeCount_;
    }
    /// Precondition: node < size(). Traversal neither allocates nor mutates.
    [[nodiscard]] std::span<const std::size_t> operator[](std::size_t node) const noexcept {
        return std::span<const std::size_t>(storage_).subspan(nodeCount_ + 1 + storage_[node],
                                                              storage_[node + 1] - storage_[node]);
    }

private:
    std::size_t nodeCount_{};
    foundation_detail::SharedBudgetVector<std::size_t> storage_;
};

} // namespace rgn::connectivity_detail

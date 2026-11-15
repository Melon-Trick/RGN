// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/declared_movement_source.h>
#include <rgn/support/quota_resource.h>
#include <cmath>
#include <vector>

namespace rgn {
namespace {
bool valid(const MovementState& state) noexcept {
    return state.position.finite() && state.velocity.finite();
}
class DeclaredSource final : public MovementSource {
    struct Node {
        MovementState state;
        std::size_t first;
    };
    struct Edge {
        SearchState from, target;
        std::size_t modelIndex;
    };
    struct Model {
        std::shared_ptr<const MovementModel> model;
        double duration;
    };

public:
    DeclaredSource(SourceRevision revision,
                   MovementBody body,
                   std::size_t maximumBytes,
                   std::pmr::memory_resource& upstream)
        : revision_(revision), body_(body), memory_(maximumBytes, upstream), nodes_(&memory_),
          edges_(&memory_), models_(&memory_) {}

    MovementStatus load(std::span<const DeclaredMovementNode> nodes,
                        std::span<const DeclaredMovementEdge> edges,
                        std::span<const DeclaredMovementModel> models,
                        WorkBudget& work) {
        // N nodes/E ordered edges/M models: O(N+E+M) construction/work and retained
        // storage, O(1) extra scratch. Reserve once: no geometric growth or sort.
        // No model prediction/copy, source callbacks, VM or upstream costs included.
        if (!work.consume(nodes.size()) || !work.consume(edges.size())
            || !work.consume(models.size()))
            return MovementStatus::workLimit;
        for (const auto& model : models)
            if (!model.model || !valid(model.initial) || !valid(model.terminal)
                || !std::isfinite(model.duration) || model.duration <= 0)
                return MovementStatus::invalidInput;
        std::size_t offset{};
        for (const auto& node : nodes) {
            if (!valid(node.state) || node.firstEdge != offset
                || node.edgeCount > edges.size() - offset)
                return MovementStatus::invalidInput;
            for (const auto& edge : edges.subspan(offset, node.edgeCount)) {
                if (edge.target.value >= nodes.size() || edge.modelIndex >= models.size())
                    return MovementStatus::invalidInput;
                const auto& model = models[edge.modelIndex];
                if (node.state != model.initial || nodes[edge.target.value].state != model.terminal)
                    return MovementStatus::invalidInput;
            }
            offset += node.edgeCount;
        }
        if (offset != edges.size())
            return MovementStatus::invalidInput;
        nodes_.reserve(nodes.size());
        edges_.reserve(edges.size());
        models_.reserve(models.size());
        for (const auto& model : models)
            models_.push_back({model.model, model.duration});
        for (std::size_t index = 0; index < nodes.size(); ++index) {
            const auto& node = nodes[index];
            nodes_.push_back({node.state, node.firstEdge});
            for (const auto& edge : edges.subspan(node.firstEdge, node.edgeCount))
                edges_.push_back({{index}, edge.target, edge.modelIndex});
        }
        return MovementStatus::ready;
    }
    DeclaredMovementSourceStatistics statistics() const noexcept {
        return {memory_.resident(), memory_.peak(), sizeof(DeclaredSource)};
    }
    SourceRevision revision() const noexcept override {
        return revision_;
    }
    MovementNodeResult state(SearchState id, WorkContext& context) override {
        if (!context.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        if (id.value >= nodes_.size())
            return {SearchSourceStatus::invalid, {}};
        return {SearchSourceStatus::ready, nodes_[id.value].state};
    }
    SearchSourceStatus
    expand(SearchState from, MovementTransitionSink& sink, WorkContext& context) override {
        if (from.value >= nodes_.size())
            return SearchSourceStatus::invalid;
        // O(out-degree), one credit/emitted edge, O(1) scratch; preserve input order
        // and stop at the first sink refusal. State/action lookup is O(1).
        const auto next = from.value + 1;
        const auto end = next == nodes_.size() ? edges_.size() : nodes_[next].first;
        for (auto index = nodes_[from.value].first; index < end; ++index) {
            if (!context.work.consume(1))
                return SearchSourceStatus::workLimit;
            if (!sink.offer(transition(index)))
                break;
        }
        return SearchSourceStatus::ready;
    }
    MovementLookup describe(SearchAction action, WorkContext& context) override {
        if (!context.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        if (action.value >= edges_.size())
            return {SearchSourceStatus::invalid, {}};
        return {SearchSourceStatus::ready, transition(action.value)};
    }

private:
    MovementTransition transition(std::size_t index) const {
        const auto& edge = edges_[index];
        const auto& model = models_[edge.modelIndex];
        return {edge.from,
                edge.target,
                {index},
                model.model,
                {nodes_[edge.from.value].state,
                 nodes_[edge.target.value].state,
                 body_,
                 model.duration}};
    }
    const SourceRevision revision_;
    const MovementBody body_;
    QuotaResource memory_;
    std::pmr::vector<Node> nodes_;
    std::pmr::vector<Edge> edges_;
    std::pmr::vector<Model> models_;
};
}
DeclaredMovementSourceBuild
makeDeclaredMovementSource(SourceRevision revision,
                           MovementBody body,
                           std::span<const DeclaredMovementNode> nodes,
                           std::span<const DeclaredMovementEdge> edges,
                           std::span<const DeclaredMovementModel> models,
                           std::size_t maximumBytes,
                           WorkBudget& work,
                           std::pmr::memory_resource& upstream) noexcept {
    if (!revision.identity || !revision.revision || !body.value)
        return {MovementStatus::invalidInput, {}, {}};
    std::shared_ptr<DeclaredSource> source;
    const auto failed = [&](MovementStatus status) {
        auto statistics = source ? source->statistics() : DeclaredMovementSourceStatistics{};
        statistics.residentBytes = statistics.controlBytes = 0;
        return DeclaredMovementSourceBuild{status, {}, statistics};
    };
    try {
        source = std::make_shared<DeclaredSource>(revision, body, maximumBytes, upstream);
        const auto status = source->load(nodes, edges, models, work);
        return status == MovementStatus::ready
                   ? DeclaredMovementSourceBuild{status, source, source->statistics()}
                   : failed(status);
    } catch (const QuotaResource::LimitExceeded&) {
        return failed(MovementStatus::memoryLimit);
    } catch (const std::bad_alloc&) {
        return failed(MovementStatus::allocationFailure);
    }
}
} // namespace rgn

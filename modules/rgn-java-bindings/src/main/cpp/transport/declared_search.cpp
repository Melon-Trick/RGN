// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "declared_input.h"
#include <rgn/movement/sampled_movement.h>
#include <rgn/support/quota_resource.h>
#include <algorithm>

using namespace rgn;
using namespace rgn_java;

namespace {
struct GraphInput {
    std::span<const RgnSampledNode> nodes;
    std::span<const RgnSampledEdge> edges;
    std::span<const RgnSampledMove> moves;
    std::span<const RgnSampledStep> steps;
};

bool validTopology(const GraphInput& graph) noexcept {
    std::size_t offset{};
    for (const auto& node : graph.nodes) {
        if (!valid(node.state) || node.firstEdge != offset
            || node.edgeCount > graph.edges.size() - offset)
            return false;
        for (const auto& edge : graph.edges.subspan(offset, node.edgeCount)) {
            if (edge.target >= graph.nodes.size() || edge.moveIndex >= graph.moves.size())
                return false;
            const auto& move = graph.moves[edge.moveIndex];
            const auto last = move.firstStep + move.stepCount - 1;
            if (!valid(move.initial) || !valid(graph.steps[last].terminal)
                || state(node.state) != state(move.initial)
                || state(graph.nodes[edge.target].state) != state(graph.steps[last].terminal))
                return false;
        }
        offset += node.edgeCount;
    }
    return offset == graph.edges.size();
}

class SampledSearchSource final : public MovementSource {
    struct Node {
        MovementState state;
        std::size_t first;
    };
    struct Edge {
        SearchState from, target;
        std::size_t moveIndex;
    };
    struct Model {
        std::shared_ptr<const MovementModel> trace;
        double duration;
    };

public:
    SampledSearchSource(SourceRevision revision, MovementBody body, std::size_t maximumBytes)
        : revision_(revision), body_(body), memory_(maximumBytes, *std::pmr::new_delete_resource()),
          nodes_(&memory_), edges_(&memory_), models_(&memory_) {}

    // N states, E edges, M models and S ticks: O(N+E+M+S) build and retained
    // data, with O(max ticks per model) scratch. Models own their sample
    // arrays separately. The graph quota covers the three PMR arrays, and
    // the wire grant also covers decoded scratch and all model allowances.
    RgnStatus load(const GraphInput& graph, RgnPlan& plan) {
        nodes_.reserve(graph.nodes.size());
        edges_.reserve(graph.edges.size());
        models_.reserve(graph.moves.size());
        for (const auto& move : graph.moves) {
            auto built = convertSampledMove(move,
                                            graph.steps.subspan(move.firstStep, move.stepCount),
                                            plan.world().revision(),
                                            plan.work,
                                            body_);
            if (!built.model)
                return wire(built.status);
            models_.push_back({std::move(built.model), static_cast<double>(move.stepCount)});
        }
        for (std::size_t index = 0; index < graph.nodes.size(); ++index) {
            const auto& node = graph.nodes[index];
            nodes_.push_back({rgn_java::state(node.state), node.firstEdge});
            for (const auto& edge : graph.edges.subspan(node.firstEdge, node.edgeCount))
                edges_.push_back({{index}, {edge.target}, edge.moveIndex});
        }
        return rgnReady;
    }

    bool limited() const noexcept {
        return memory_.exhausted();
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

    // O(out-degree) with one credit per edge and O(1) scratch. State and
    // action lookups are O(1), without rescanning the graph or copying traces.
    SearchSourceStatus
    expand(SearchState from, MovementTransitionSink& sink, WorkContext& context) override {
        if (from.value >= nodes_.size())
            return SearchSourceStatus::invalid;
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
        const auto& model = models_[edge.moveIndex];
        return {edge.from,
                edge.target,
                {index},
                model.trace,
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
} // namespace

RgnStatus rgnOpenSampledSearch(const RgnGroundInput* input,
                               const RgnSampledNode* nodes,
                               uint64_t nodeCount,
                               uint64_t start,
                               uint64_t goal,
                               const RgnSampledEdge* edges,
                               uint64_t edgeCount,
                               const RgnSampledMove* moves,
                               uint64_t moveCount,
                               const RgnSampledStep* steps,
                               uint64_t stepCount,
                               const RgnGroundHost* host,
                               RgnPlan** handle,
                               RgnPlanReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!handle || !output)
        return rgnInvalid;
    *handle = nullptr;
    *output = {};
    if (!input || !nodes || start >= nodeCount || goal >= nodeCount || (edgeCount && !edges)
        || (moveCount && !moves) || (stepCount && !steps) || !host || !host->validate
        || !validSequenceInput(*input))
        return output->status = rgnInvalid;
    const auto strategy = strategyKey(input->strategy);
    if (strategy.empty())
        return output->status = rgnInvalid;
    auto remaining = input->inputBytes;
    if (nodeCount > input->sourceStates || moveCount > input->movementChoices
        || !chargeBytes(remaining, nodeCount, sizeof(RgnSampledNode))
        || !chargeBytes(remaining, edgeCount, sizeof(RgnSampledEdge))
        || !chargeBytes(remaining, moveCount, sizeof(RgnSampledMove))
        || !chargeBytes(remaining, stepCount, sizeof(RgnSampledStep))
        || !chargeBytes(remaining, stepCount, sizeof(SampledMovementStep)))
        return output->status = rgnMemoryLimit;
    const CallGuard call;
    try {
        auto plan = std::make_unique<RgnPlan>(*host, *input);
        if (!plan->work.consume(nodeCount) || !plan->work.consume(edgeCount)
            || !plan->work.consume(moveCount) || !plan->work.consume(stepCount))
            return planReport(*output, *plan, rgnWorkLimit);
        const GraphInput graph{
            {nodes, nodeCount}, {edges, edgeCount}, {moves, moveCount}, {steps, stepCount}};
        const auto budget = chargeSampledModels(graph.moves, graph.steps.size(), remaining);
        if (budget != rgnReady)
            return planReport(*output, *plan, budget);
        if (!validTopology(graph) || state(input->initial) != state(graph.nodes[start].state)
            || state(input->terminal) != state(graph.nodes[goal].state))
            return planReport(*output, *plan, rgnInvalid);
        auto source =
            std::make_shared<SampledSearchSource>(revision(input->request),
                                                  MovementBody{input->body},
                                                  std::min(remaining, input->sourceBytes));
        try {
            const auto status = source->load(graph, *plan);
            if (status != rgnReady)
                return planReport(*output, *plan, status);
        } catch (const std::bad_alloc&) {
            if (source->limited())
                return planReport(*output, *plan, rgnMemoryLimit);
            throw;
        }
        auto builder = NavigationBuilder()
                           .body({input->body}, plan->world())
                           .source(std::move(source), {start}, {goal});
        const auto status = finishPlanning(*plan,
                                           builder,
                                           groundSettings(*plan, *input, strategy),
                                           {input->body},
                                           input->request,
                                           input->initial,
                                           input->terminal);
        planReport(*output, *plan, status);
        if (status == rgnReady || status == rgnPlanning)
            *handle = plan.release();
        return status;
    } catch (const std::bad_alloc&) {
        return output->status = rgnAllocationFailure;
    } catch (...) {
        return output->status = rgnNativeFailure;
    }
}

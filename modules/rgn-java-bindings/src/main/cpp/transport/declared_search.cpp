// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "declared_input.h"
#include <rgn/movement/sampled_movement.h>
#include <rgn/planning/declared_movement_source.h>
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <utility>

using namespace rgn;
using namespace rgn_java;

namespace {
struct GraphInput {
    std::span<const RgnSampledNode> nodes;
    std::span<const RgnSampledEdge> edges;
    std::span<const RgnSampledMove> moves;
    std::span<const RgnSampledStep> steps;
};

DeclaredMovementSourceBuild loadSource(const GraphInput& graph,
                                       RgnPlan& plan,
                                       const RgnGroundInput& input,
                                       std::uint64_t& remaining) {
    const auto before = remaining;
    if (!chargeBytes(remaining, graph.nodes.size(), sizeof(DeclaredMovementNode))
        || !chargeBytes(remaining, graph.edges.size(), sizeof(DeclaredMovementEdge))
        || !chargeBytes(remaining, graph.moves.size(), sizeof(DeclaredMovementModel)))
        return {MovementStatus::memoryLimit, {}, {}};
    // Bounded wire adaptation only. The owning CSR source and its validation
    // live in planning and are shared with other language bindings.
    QuotaResource conversion(before - remaining, *std::pmr::new_delete_resource());
    std::pmr::vector<DeclaredMovementNode> nodes(&conversion);
    std::pmr::vector<DeclaredMovementEdge> edges(&conversion);
    std::pmr::vector<DeclaredMovementModel> models(&conversion);
    nodes.reserve(graph.nodes.size());
    edges.reserve(graph.edges.size());
    models.reserve(graph.moves.size());
    for (const auto& move : graph.moves) {
        auto built = convertSampledMove(move,
                                        graph.steps.subspan(move.firstStep, move.stepCount),
                                        plan.world().revision(),
                                        plan.work,
                                        {input.body});
        if (!built.model)
            return {built.status, {}, {}};
        models.push_back({std::move(built.model),
                          state(move.initial),
                          state(graph.steps[move.firstStep + move.stepCount - 1].terminal),
                          static_cast<double>(move.stepCount)});
    }
    for (const auto& node : graph.nodes) {
        if (!valid(node.state) || !std::in_range<std::size_t>(node.firstEdge)
            || !std::in_range<std::size_t>(node.edgeCount))
            return {MovementStatus::invalidInput, {}, {}};
        nodes.push_back({state(node.state),
                         static_cast<std::size_t>(node.firstEdge),
                         static_cast<std::size_t>(node.edgeCount)});
    }
    for (const auto& edge : graph.edges) {
        if (!std::in_range<std::size_t>(edge.moveIndex))
            return {MovementStatus::invalidInput, {}, {}};
        edges.push_back({{edge.target}, static_cast<std::size_t>(edge.moveIndex)});
    }
    return makeDeclaredMovementSource(revision(input.request),
                                      {input.body},
                                      nodes,
                                      edges,
                                      models,
                                      std::min(remaining, input.sourceBytes),
                                      plan.work);
}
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
        if (state(input->initial) != state(graph.nodes[start].state)
            || state(input->terminal) != state(graph.nodes[goal].state))
            return planReport(*output, *plan, rgnInvalid);
        const auto source = loadSource(graph, *plan, *input, remaining);
        if (source.status != MovementStatus::ready)
            return planReport(*output, *plan, wire(source.status));
        auto builder = NavigationBuilder()
                           .body({input->body}, plan->world())
                           .source(source.source, {start}, {goal});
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
    } catch (const QuotaResource::LimitExceeded&) {
        return output->status = rgnMemoryLimit;
    } catch (const std::bad_alloc&) {
        return output->status = rgnAllocationFailure;
    } catch (...) {
        return output->status = rgnNativeFailure;
    }
}

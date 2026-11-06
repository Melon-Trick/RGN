// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"
#include <cmath>
#include <vector>

using namespace rgn;
using namespace rgn_java;

namespace {
bool validSequenceInput(const RgnGroundInput& input) noexcept {
    const auto nonnegative = [](double value) { return std::isfinite(value) && value >= 0; };
    return valid(input.initial) && valid(input.terminal) && vector(input.gravity).finite()
           && input.world.identity && input.world.revision && input.request.identity
           && input.request.revision && input.body && nonnegative(input.positionError)
           && nonnegative(input.velocityError) && nonnegative(input.timeError)
           && std::isfinite(input.maximumStep) && input.maximumStep > 0;
}

RgnStatus prepareSequence(RgnPlan& plan,
                          const RgnGroundInput& input,
                          std::span<const RgnMove> moves,
                          std::span<const RgnDeclaredPhase> declared) {
    // O(M+P) conversion work and scratch for M models and P phase descriptors.
    // One shared model per choice. The sequence builder separately accounts its
    // own retained candidates, validations and per-phase preparation scratch.
    std::vector<std::shared_ptr<const MovementModel>> models;
    models.reserve(moves.size());
    for (const auto& item : moves) {
        const auto model = makeModel(item);
        if (!model.model)
            return wire(model.status);
        models.push_back(model.model);
    }
    std::vector<MovementPhase> phases;
    phases.reserve(declared.size());
    for (const auto& phase : declared) {
        if (phase.moveIndex >= moves.size() || !valid(phase.terminal))
            return rgnInvalid;
        phases.push_back({models[phase.moveIndex], {}, phase.duration, state(phase.terminal)});
    }
    auto prepared =
        MovementSequenceBuilder()
            .phases(phases)
            .checks(plan.checks)
            .limits({input.sequencePhases, input.sequenceScratchBytes, input.sequenceBytes})
            .prepare({state(input.initial), state(input.terminal), {input.body}},
                     plan.world,
                     nullptr,
                     revision(input.request),
                     plan.work,
                     *std::pmr::new_delete_resource());
    if (prepared.refusal == MovementRefusal::collision)
        return rgnCollision;
    plan.declared = std::move(prepared.sequence);
    return wire(prepared.status);
}
} // namespace

RgnStatus rgnPrepareGroundSequence(const RgnGroundInput* input,
                                   const RgnMove* moves,
                                   uint64_t moveCount,
                                   const RgnDeclaredPhase* phases,
                                   uint64_t phaseCount,
                                   const RgnGroundHost* host,
                                   RgnPlan** handle,
                                   RgnPlanReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!handle || !output)
        return rgnInvalid;
    *handle = nullptr;
    *output = {};
    if (!input || (moveCount && !moves) || (phaseCount && (!phases || !moveCount)) || !host
        || !host->validate || !validSequenceInput(*input))
        return output->status = rgnInvalid;
    constexpr auto modelBytes = sizeof(std::shared_ptr<const MovementModel>);
    if (moveCount > input->movementChoices || phaseCount > input->sequencePhases
        || moveCount > input->inputBytes / modelBytes
        || phaseCount > (input->inputBytes - moveCount * modelBytes) / sizeof(MovementPhase))
        return output->status = rgnMemoryLimit;
    const CallGuard call;
    try {
        auto plan = std::make_unique<RgnPlan>(*host, *input);
        if (!plan->work.consume(moveCount) || !plan->work.consume(phaseCount))
            return planReport(*output, *plan, rgnWorkLimit);
        const auto status =
            prepareSequence(*plan, *input, {moves, moveCount}, {phases, phaseCount});
        planReport(*output, *plan, status);
        if (status == rgnReady)
            *handle = plan.release();
        return status;
    } catch (const std::bad_alloc&) {
        return output->status = rgnAllocationFailure;
    } catch (...) {
        return output->status = rgnNativeFailure;
    }
}

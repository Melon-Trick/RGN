// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "declared_input.h"
#include <rgn/movement/sampled_movement.h>
#include <cmath>
#include <vector>

using namespace rgn;
using namespace rgn_java;

bool rgn_java::validSequenceInput(const RgnGroundInput& input) noexcept {
    const auto nonnegative = [](double value) { return std::isfinite(value) && value >= 0; };
    return valid(input.initial) && valid(input.terminal) && vector(input.gravity).finite()
           && input.world.identity && input.world.revision && input.request.identity
           && input.request.revision && input.body && nonnegative(input.positionError)
           && nonnegative(input.velocityError) && nonnegative(input.timeError)
           && std::isfinite(input.maximumStep) && input.maximumStep > 0;
}

bool rgn_java::chargeBytes(uint64_t& remaining, uint64_t count, std::size_t stride) noexcept {
    if (count > remaining / stride || count > std::size_t(PTRDIFF_MAX) / stride)
        return false;
    remaining -= count * stride;
    return true;
}

MovementCreation rgn_java::convertSampledMove(const RgnSampledMove& move,
                                              std::span<const RgnSampledStep> input,
                                              SourceRevision source,
                                              WorkBudget& work,
                                              MovementBody body,
                                              std::pmr::memory_resource& scratch) {
    const auto contact = movementContact(move.contact);
    if (!valid(move.initial) || !contact)
        return {MovementStatus::invalidInput, {}};
    std::pmr::vector<SampledMovementStep> decoded(&scratch);
    decoded.reserve(input.size());
    for (const auto& item : input) {
        const auto bounds =
            Aabb::fromCorners(vector(item.sweep.minimum), vector(item.sweep.maximum));
        if (!valid(item.terminal) || !bounds)
            return {MovementStatus::invalidInput, {}};
        decoded.push_back({state(item.terminal), *bounds});
    }
    return makeSampledMovement({source,
                                revision(move.model),
                                body,
                                state(move.initial),
                                decoded,
                                *contact,
                                move.cost,
                                move.priority},
                               move.maximumBytes,
                               work,
                               *std::pmr::new_delete_resource());
}

RgnStatus rgn_java::chargeSampledModels(std::span<const RgnSampledMove> moves,
                                        std::size_t stepCount,
                                        uint64_t& remaining) noexcept {
    std::size_t offset{};
    for (const auto& move : moves) {
        if (move.firstStep != offset || !move.stepCount || move.stepCount > stepCount - offset)
            return rgnInvalid;
        if (move.maximumBytes > remaining)
            return rgnMemoryLimit;
        remaining -= move.maximumBytes;
        offset += move.stepCount;
    }
    return offset == stepCount ? rgnReady : rgnInvalid;
}

namespace {
struct SampledChoices {
    std::span<const RgnSampledMove> moves;
    std::span<const RgnSampledStep> steps;
};

RgnStatus prepareSequence(RgnPlan& plan,
                          const RgnGroundInput& input,
                          std::span<const RgnMove> moves,
                          SampledChoices sampled,
                          uint64_t remainingBytes,
                          std::span<const RgnDeclaredPhase> declared) {
    // M model choices, P phases and S sampled ticks: O(M+P+S) work,
    // O(M+P+largest trace) temporary storage and O(S) retained tick data.
    // Each model is shared by its phases. Allocator metadata, model control
    // and sequence preparation/validation costs have separate accounting.
    const auto sampledStatus =
        chargeSampledModels(sampled.moves, sampled.steps.size(), remainingBytes);
    if (sampledStatus != rgnReady)
        return sampledStatus;
    std::vector<std::shared_ptr<const MovementModel>> models;
    models.reserve(moves.size() + sampled.moves.size());
    for (const auto& item : moves) {
        const auto model = makeModel(item);
        if (!model.model)
            return wire(model.status);
        models.push_back(model.model);
    }
    for (const auto& item : sampled.moves) {
        auto model = convertSampledMove(item,
                                        sampled.steps.subspan(item.firstStep, item.stepCount),
                                        plan.world().revision(),
                                        plan.work,
                                        {input.body});
        if (!model.model)
            return wire(model.status);
        models.push_back(std::move(model.model));
    }
    std::vector<MovementPhase> phases;
    phases.reserve(declared.size());
    for (const auto& phase : declared) {
        if (phase.moveIndex >= models.size() || !valid(phase.terminal))
            return rgnInvalid;
        phases.push_back({models[phase.moveIndex], {}, phase.duration, state(phase.terminal)});
    }
    auto prepared =
        MovementSequenceBuilder()
            .phases(phases)
            .checks(plan.checks)
            .limits({input.sequencePhases, input.sequenceScratchBytes, input.sequenceBytes})
            .prepare({state(input.initial), state(input.terminal), {input.body}},
                     plan.world(),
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
    return rgnPrepareGroundSequenceWithSamples(
        input, moves, moveCount, nullptr, 0, nullptr, 0, phases, phaseCount, host, handle, output);
}

RgnStatus rgnPrepareGroundSequenceWithSamples(const RgnGroundInput* input,
                                              const RgnMove* moves,
                                              uint64_t moveCount,
                                              const RgnSampledMove* sampled,
                                              uint64_t sampledCount,
                                              const RgnSampledStep* steps,
                                              uint64_t stepCount,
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
    if (!input || (moveCount && !moves) || (sampledCount && !sampled) || (stepCount && !steps)
        || (phaseCount && (!phases || (!moveCount && !sampledCount))) || !host || !host->validate
        || !validSequenceInput(*input))
        return output->status = rgnInvalid;
    if (moveCount > input->movementChoices || sampledCount > input->movementChoices - moveCount
        || phaseCount > input->sequencePhases)
        return output->status = rgnMemoryLimit;
    auto remainingBytes = input->inputBytes;
    const auto choiceCount = moveCount + sampledCount;
    if (!chargeBytes(remainingBytes, choiceCount, sizeof(std::shared_ptr<const MovementModel>))
        || !chargeBytes(remainingBytes, phaseCount, sizeof(MovementPhase)))
        return output->status = rgnMemoryLimit;
    if ((sampledCount || stepCount)
        && (!chargeBytes(remainingBytes, moveCount, sizeof(RgnMove))
            || !chargeBytes(remainingBytes, sampledCount, sizeof(RgnSampledMove))
            || !chargeBytes(remainingBytes, stepCount, sizeof(RgnSampledStep))
            || !chargeBytes(remainingBytes, stepCount, sizeof(SampledMovementStep))
            || !chargeBytes(remainingBytes, phaseCount, sizeof(RgnDeclaredPhase))))
        return output->status = rgnMemoryLimit;
    const CallGuard call;
    try {
        auto plan = std::make_unique<RgnPlan>(*host, *input);
        if (!plan->work.consume(choiceCount) || !plan->work.consume(phaseCount)
            || !plan->work.consume(stepCount))
            return planReport(*output, *plan, rgnWorkLimit);
        const auto status = prepareSequence(*plan,
                                            *input,
                                            {moves, moveCount},
                                            {{sampled, sampledCount}, {steps, stepCount}},
                                            remainingBytes,
                                            {phases, phaseCount});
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

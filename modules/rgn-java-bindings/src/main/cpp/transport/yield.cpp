// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "avoidance_snapshot.h"
#include "plan.h"
#include "steering_wire.h"
#include <rgn/motion/yield.h>
#include <utility>

namespace {
using namespace rgn;
using namespace rgn_java;
using namespace rgn_java::steering_wire;

std::optional<YieldMode> yieldMode(RgnYieldMode value) noexcept {
    switch (value) {
        case rgnYieldModeApproach:
            return YieldMode::approach;
        case rgnYieldModeGiveWay:
            return YieldMode::giveWay;
        case rgnYieldModeUntilClear:
            return YieldMode::untilClear;
        default:
            return {};
    }
}

std::optional<RgnYieldAction> wireAction(YieldAction value) noexcept {
    switch (value) {
        case YieldAction::approach:
            return rgnYieldActionApproach;
        case YieldAction::giveWay:
            return rgnYieldActionGiveWay;
        case YieldAction::hold:
            return rgnYieldActionHold;
        case YieldAction::resume:
            return rgnYieldActionResume;
    }
    return {};
}

bool writeGuidance(const std::optional<SteeringComposition>& steering,
                   RgnYieldReport& output) noexcept {
    if (!steering) {
        output.guidance = rgnYieldGuidanceNone;
    } else if (steering->linear == steeringAlgorithms::arrive) {
        output.guidance = rgnYieldGuidanceArrive;
        output.target = wire(steering->target.position);
    } else if (steering->linear == steeringAlgorithms::stop && steering->terminalSpeedLimit) {
        output.guidance = rgnYieldGuidanceStop;
        output.terminalSpeedLimit = *steering->terminalSpeedLimit;
    } else {
        return false;
    }
    return true;
}
} // namespace

extern "C" RgnStatus rgnSteeringEvaluateYield(const RgnAvoidanceSnapshot* snapshot,
                                              const RgnYieldInput* input,
                                              RgnYieldReport* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    const AvoidancePopulation* population{};
    if (const auto status = borrowPopulation(snapshot, population); status != rgnReady)
        return status;
    if (!input || !valid(input->observed) || input->released > 1 || input->hasWaitingPoint > 1
        || input->reserved != 0 || !std::in_range<std::size_t>(input->selfIndex))
        return rgnInvalid;
    const auto mode = yieldMode(input->mode);
    const auto conflict =
        Aabb::fromCorners(vector(input->conflict.minimum), vector(input->conflict.maximum));
    if (!mode || !conflict)
        return rgnInvalid;

    // One fixed request and report take O(1) transport work and stack space.
    // The borrowed population and its budgeted clearance query stay in the kernel.
    const auto observed = observation(input->observed);
    const auto observedEpoch = epoch(input->epoch);
    const YieldDirective directive{
        revision(input->interaction),
        revision(input->population),
        {input->yielding},
        {input->priority},
        *conflict,
        *mode,
        input->released != 0,
        input->hasWaitingPoint ? std::optional{vector(input->waitingPoint)} : std::nullopt};
    WorkBudget work(input->work);
    const auto result = evaluateYield(*population,
                                      directive,
                                      {observed,
                                       static_cast<std::size_t>(input->selfIndex),
                                       revision(input->expectedInteraction),
                                       observedEpoch},
                                      {input->holdRadius, input->clearanceHorizon},
                                      work);
    output->work = work.used();
    if (result.status != NeighborStatus::ready)
        return neighborStatus(result.status);
    if (!result.preference)
        return rgnNativeFailure;
    const auto action = wireAction(result.preference->action);
    if (!action || !writeGuidance(result.preference->steering, *output))
        return rgnNativeFailure;
    output->action = *action;
    output->possibleBlockers = result.preference->possibleBlockers;
    output->epoch = wireEpoch(observedEpoch);
    return rgnReady;
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"
#include "steering_wire.h"
#include <rgn/motion/passing_side.h>

namespace {
using namespace rgn;
using namespace rgn_java;
using namespace rgn_java::steering_wire;

template <class Resolve>
RgnStatus resolveSide(const RgnSteeringSideGuide* input,
                      uint64_t maximumWork,
                      RgnSteeringSideReport* output,
                      Resolve&& resolve) noexcept {
    if (!output)
        return rgnInvalid;
    *output = {};
    if (!input || input->reserved != 0
        || (input->side != rgnSteeringSideLeft && input->side != rgnSteeringSideRight))
        return reportStatus(SteeringStatus::invalidInput, output->issue);

    // Fixed-size values take O(1) conversion work and stack space. The
    // correction owns its geometry and points only to a static strategy key.
    const auto frame = frameObservation(input->frame);
    const SideGuide guide{frame, input->minimumOffset, input->maximumOffset};
    const SideGuideEpoch expected{epoch(input->expected), revision(input->expectedGuide)};
    const auto side = input->side == rgnSteeringSideLeft ? SteeringSide::left : SteeringSide::right;
    WorkBudget work(maximumWork);
    const auto result = resolve(guide, expected, side, work);
    output->work = work.used();
    if (result.status == SteeringStatus::ready) {
        if (!result.normal || result.normal->strategy != steeringAlgorithms::maintainPlane)
            return rgnNativeFailure;
        const auto& target = result.normal->target;
        constexpr auto key = steeringAlgorithms::maintainPlane;
        output->normal = {{key.data(), key.size()},
                          wire(target.origin),
                          wire(target.normal),
                          target.signedDistance,
                          wireEpoch(target.epoch)};
        output->hasNormal = 1;
    }
    return reportStatus(result.status, output->issue);
}
} // namespace

extern "C" RgnStatus rgnSteeringResolveKeepSide(const RgnSteeringSideGuide* guide,
                                                double offset,
                                                uint64_t maximumWork,
                                                RgnSteeringSideReport* output) {
    return resolveSide(
        guide,
        maximumWork,
        output,
        [&](const SideGuide& native, SideGuideEpoch expected, SteeringSide side, WorkBudget& work) {
            return resolveKeepSide(native, expected, side, offset, work);
        });
}

extern "C" RgnStatus rgnSteeringResolvePassingSide(const RgnSteeringSideGuide* guide,
                                                   const RgnSteeringPassingInput* input,
                                                   uint64_t maximumWork,
                                                   RgnSteeringSideReport* output) {
    return resolveSide(
        guide,
        maximumWork,
        output,
        [&](const SideGuide& native, SideGuideEpoch expected, SteeringSide side, WorkBudget& work)
            -> SidePreferenceResult {
            if (!input || !valid(input->current) || !valid(input->sampled))
                return {SteeringStatus::invalidInput, {}};
            const auto& body = input->bodyEnvelope;
            const auto& obstacle = input->obstacleEnvelope;
            const auto bodyEnvelope = Aabb::fromCorners(vector(body.minimum), vector(body.maximum));
            const auto obstacleEnvelope =
                Aabb::fromCorners(vector(obstacle.minimum), vector(obstacle.maximum));
            if (!bodyEnvelope || !obstacleEnvelope)
                return {SteeringStatus::invalidInput, {}};
            const auto current = observation(input->current);
            const auto sampled = observation(input->sampled);
            return resolvePassingSide(
                native,
                expected,
                side,
                current,
                {sampled, *bodyEnvelope, *obstacleEnvelope, epoch(input->epoch)},
                {input->minimumOffset, input->clearance},
                work);
        });
}

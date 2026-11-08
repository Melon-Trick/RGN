// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "avoidance_snapshot.h"
#include "plan.h"
#include "steering_wire.h"
#include <rgn/motion/traffic_steering.h>
#include <utility>

namespace {
using namespace rgn;
using namespace rgn_java;
using namespace rgn_java::steering_wire;

std::optional<RgnTrafficStage> wireStage(TrafficStage value) noexcept {
    switch (value) {
        case TrafficStage::shiftToPass:
            return rgnTrafficShiftToPass;
        case TrafficStage::pass:
            return rgnTrafficPass;
        case TrafficStage::returnToLane:
            return rgnTrafficReturnToLane;
        case TrafficStage::matchFlow:
            return rgnTrafficMatchFlow;
        case TrafficStage::joinFlow:
            return rgnTrafficJoinFlow;
    }
    return {};
}

template <class Evaluate>
RgnStatus evaluateTraffic(const RgnAvoidanceSnapshot* snapshot,
                          const RgnTrafficInput* input,
                          RgnTrafficReport* output,
                          Evaluate&& evaluate) noexcept {
    if (!output)
        return rgnInvalid;
    *output = {};
    const AvoidancePopulation* population{};
    if (const auto status = borrowPopulation(snapshot, population); status != rgnReady)
        return status;
    if (!input || !valid(input->observed) || !std::in_range<std::size_t>(input->selfIndex))
        return reportStatus(SteeringStatus::invalidInput, output->issue);

    // Fixed metadata and snapshot indices take O(1) conversion work and stack
    // space. No observation array is copied or allocated by this transport.
    const auto frame = frameObservation(input->frame);
    const SideGuide guide{frame, input->minimumOffset, input->maximumOffset};
    const auto self = observation(input->observed);
    const TrafficObservation observed{self,
                                      static_cast<std::size_t>(input->selfIndex),
                                      revision(input->population),
                                      {epoch(input->expected), revision(input->expectedGuide)}};
    WorkBudget work(input->work);
    const auto result = evaluate(*population, guide, observed, work);
    output->work = work.used();
    if (result.status != SteeringStatus::ready)
        return reportStatus(result.status, output->issue);
    if (!result.preference)
        return rgnReady;
    const auto& preference = *result.preference;
    const auto stage = wireStage(preference.stage);
    const auto* velocity = std::get_if<SteeringVelocityTarget>(&preference.drive.target);
    if (!stage || !velocity || preference.drive.strategy != steeringAlgorithms::moveVelocity
        || (preference.normal && preference.normal->strategy != steeringAlgorithms::maintainPlane))
        return rgnNativeFailure;
    output->stage = *stage;
    output->drive.strategy = wireBuiltinKey(preference.drive.strategy);
    output->drive.epoch = wireEpoch(preference.drive.epoch);
    output->drive.kind = rgnSteeringDriveVelocity;
    output->drive.value.velocity = wire(velocity->velocity);
    if (preference.normal) {
        output->normal = wirePlaneCorrection(*preference.normal);
        output->hasNormal = 1;
    }
    output->hasPreference = 1;
    return rgnReady;
}
} // namespace

extern "C" RgnStatus rgnSteeringEvaluateOvertake(const RgnAvoidanceSnapshot* snapshot,
                                                 const RgnTrafficInput* input,
                                                 const RgnOvertakeInput* maneuver,
                                                 RgnTrafficReport* output) {
    return evaluateTraffic(
        snapshot,
        input,
        output,
        [&](const AvoidancePopulation& population,
            const SideGuide& guide,
            const TrafficObservation& observed,
            WorkBudget& work) -> TrafficResult {
            if (!maneuver || maneuver->reserved != 0
                || !std::in_range<std::size_t>(maneuver->slower)
                || (maneuver->side != rgnSteeringSideLeft
                    && maneuver->side != rgnSteeringSideRight))
                return {SteeringStatus::invalidInput, {}};
            const auto side =
                maneuver->side == rgnSteeringSideLeft ? SteeringSide::left : SteeringSide::right;
            return evaluateOvertake(population,
                                    guide,
                                    observed,
                                    static_cast<std::size_t>(maneuver->slower),
                                    side,
                                    {maneuver->cruiseSpeed,
                                     maneuver->minimumSpeedAdvantage,
                                     maneuver->returnGap,
                                     {maneuver->minimumOffset, maneuver->clearance}},
                                    work);
        });
}

extern "C" RgnStatus rgnSteeringEvaluateMerge(const RgnAvoidanceSnapshot* snapshot,
                                              const RgnTrafficInput* input,
                                              const RgnMergeInput* maneuver,
                                              RgnTrafficReport* output) {
    return evaluateTraffic(snapshot,
                           input,
                           output,
                           [&](const AvoidancePopulation& population,
                               const SideGuide& guide,
                               const TrafficObservation& observed,
                               WorkBudget& work) -> TrafficResult {
                               if (!maneuver || !std::in_range<std::size_t>(maneuver->front)
                                   || !std::in_range<std::size_t>(maneuver->rear))
                                   return {SteeringStatus::invalidInput, {}};
                               return evaluateMerge(population,
                                                    guide,
                                                    observed,
                                                    {static_cast<std::size_t>(maneuver->front),
                                                     static_cast<std::size_t>(maneuver->rear)},
                                                    {maneuver->minimumGap,
                                                     maneuver->maximumSpeed,
                                                     maneuver->speedTolerance,
                                                     maneuver->horizon},
                                                    work);
                           });
}

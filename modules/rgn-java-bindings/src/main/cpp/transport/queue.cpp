// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "avoidance_snapshot.h"
#include "plan.h"
#include "steering_wire.h"
#include <rgn/motion/queue.h>
#include <algorithm>
#include <limits>

namespace {
using namespace rgn;
using namespace rgn_java;
using namespace rgn_java::steering_wire;

std::size_t boundedIndex(uint64_t value) noexcept {
    // Saturated values remain outside any realizable snapshot on narrower ABIs.
    return static_cast<std::size_t>(
        std::min<uint64_t>(value, std::numeric_limits<std::size_t>::max()));
}
} // namespace

extern "C" RgnStatus rgnSteeringEvaluateQueue(const RgnAvoidanceSnapshot* snapshot,
                                              const RgnQueueInput* input,
                                              RgnQueueReport* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    const AvoidancePopulation* population{};
    if (const auto status = borrowPopulation(snapshot, population); status != rgnReady)
        return status;
    if (!input || !valid(input->observed))
        return reportStatus(SteeringStatus::invalidInput, output->issue);

    // Two snapshot indices and fixed metadata take O(1) conversion work
    // and stack space. No roster is copied and no heap storage is retained.
    const QueueLink link{revision(input->order),
                         revision(input->population),
                         boundedIndex(input->count),
                         boundedIndex(input->selfIndex),
                         boundedIndex(input->predecessorIndex)};
    const auto observed = observation(input->observed);
    const auto& limits = input->settings;
    WorkBudget work(input->work);
    const auto result = evaluateQueueLink(*population->source(),
                                          link,
                                          {observed,
                                           boundedIndex(input->rank),
                                           revision(input->expectedOrder),
                                           epoch(input->epoch),
                                           vector(input->forward)},
                                          {limits.minimumGap,
                                           limits.timeHeadway,
                                           limits.responseTime,
                                           limits.maximumSpeed,
                                           limits.brakingDeceleration},
                                          work);
    output->work = work.used();
    if (const auto& preference = result.preference) {
        const auto* target = std::get_if<SteeringVelocityTarget>(&preference->drive.target);
        if (!target)
            return rgnNativeFailure;
        output->velocity = wire(target->velocity);
        output->epoch = wireEpoch(preference->drive.epoch);
        output->gap = preference->gap;
        output->terminalSpeedLimit = preference->terminalSpeedLimit;
        output->predecessor = preference->predecessor.value;
        output->hasPreference = 1;
    }
    return reportStatus(result.status, output->issue);
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/steering.h>
#include "../detail/exploration_random.h"
#include <cmath>
#include <limits>

namespace rgn {
SteeringRandomPointResult selectSteeringRandomPoint(const SteeringDestinationSet& destinations,
                                                    SteeringEpoch expected,
                                                    SteeringExplorationSample sample,
                                                    WorkBudget& work) noexcept {
    const auto fail = [&](SteeringStatus status) {
        return SteeringRandomPointResult{status, {}, sample.offset};
    };
    if (!destinations.epoch.frame.identity || !destinations.epoch.frame.revision
        || !expected.frame.identity || !expected.frame.revision || !destinations.revision.identity
        || !destinations.revision.revision || !std::isfinite(destinations.epoch.time)
        || !std::isfinite(expected.time))
        return fail(SteeringStatus::invalidInput);
    if (destinations.epoch.frame != expected.frame)
        return fail(SteeringStatus::incompatibleFrame);
    if (destinations.epoch.time != expected.time)
        return fail(SteeringStatus::staleTarget);
    if (destinations.points.empty())
        return fail(SteeringStatus::missingRegionCandidate);

    static_assert(sizeof(std::size_t) <= sizeof(std::uint64_t));
    const auto count = static_cast<std::uint64_t>(destinations.points.size());
    const auto threshold = (std::uint64_t{0} - count) % count;
    // Reject the excess of 2^64 over a multiple of count before applying modulo.
    // O(D) time for D draws charged to work, O(1) scratch, one point read.
    // The host retains the list, and navigation accounts for reachability.
    for (auto offset = sample.offset; offset != std::numeric_limits<std::uint64_t>::max();) {
        if (!work.consume(1))
            return fail(SteeringStatus::workLimit);
        const auto word = steering_detail::explorationWord(sample.seed, offset++);
        if (word < threshold)
            continue;
        const auto index = static_cast<std::size_t>(word % count);
        const auto point = destinations.points[index];
        if (!point.finite())
            return fail(SteeringStatus::invalidInput);
        return {SteeringStatus::ready,
                SteeringRandomPoint{index,
                                    {point,
                                     SteeringTargetMotion{{},
                                                          expected.frame,
                                                          destinations.revision,
                                                          expected.time,
                                                          expected.time,
                                                          SteeringTargetTimeModel::instantaneous}}},
                offset};
    }
    return fail(SteeringStatus::numericRange);
}
} // namespace rgn

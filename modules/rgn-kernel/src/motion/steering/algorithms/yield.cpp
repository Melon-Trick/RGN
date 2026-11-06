// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/yield.h>
#include "../../detail/peer_query_bounds.h"
#include "../detail/steering_snapshot.h"
#include <cmath>

namespace rgn {
namespace {
NeighborStatus snapshotStatus(SteeringStatus status) noexcept {
    switch (status) {
        case SteeringStatus::ready:
            return NeighborStatus::ready;
        case SteeringStatus::incompatibleFrame:
            return NeighborStatus::incompatibleFrame;
        case SteeringStatus::staleTarget:
            return NeighborStatus::stale;
        default:
            return NeighborStatus::invalidInput;
    }
}
YieldResult hold(std::size_t blockers) noexcept {
    SteeringComposition steering{};
    steering.linear = steeringAlgorithms::stop;
    steering.terminalSpeedLimit = 0;
    return {NeighborStatus::ready, YieldPreference{YieldAction::hold, steering, blockers}};
}
} // namespace

YieldResult evaluateYield(const AvoidancePopulation& population,
                          const YieldDirective& directive,
                          const YieldObservation& observed,
                          const YieldSettings& settings,
                          WorkBudget& work) noexcept {
    using namespace interval_detail;
    if (!work.consume(1))
        return {NeighborStatus::workLimit, {}};
    const auto* source = population.source();
    if (!source || observed.selfIndex >= source->observations().size()
        || !steering_detail::validSteeringRevision(directive.interaction)
        || !steering_detail::validSteeringRevision(observed.interaction)
        || !directive.priority.value || !directive.yielding.value
        || directive.priority.value == directive.yielding.value
        || directive.yielding.value != observed.self.body.value
        || (directive.mode != YieldMode::approach && directive.mode != YieldMode::giveWay
            && directive.mode != YieldMode::untilClear)
        || bool(directive.waitingPoint) != (directive.mode != YieldMode::untilClear))
        return {NeighborStatus::invalidInput, {}};
    const auto& bounds = population.settings();
    if (!std::isfinite(settings.holdRadius) || settings.holdRadius < 0
        || !std::isfinite(settings.clearanceHorizon) || settings.clearanceHorizon <= 0
        || settings.clearanceHorizon > bounds.horizon)
        return {NeighborStatus::invalidSettings, {}};
    const auto& description = source->description();
    const auto status = snapshotStatus(steering_detail::validateSteeringSnapshot(
        description, directive.population, observed.epoch));
    if (status != NeighborStatus::ready)
        return {status, {}};
    const auto& self = source->observations()[observed.selfIndex].observation;
    if (directive.interaction != observed.interaction || observed.self.time != observed.epoch.time
        || !steering_detail::sameSteeringObservation(self, observed.self))
        return {NeighborStatus::stale, {}};
    if (directive.waitingPoint) {
        const auto radius = bounds.maximumActorRadius;
        const auto holdRadius = settings.holdRadius;
        const auto margin = add({radius, radius}, {holdRadius, holdRadius});
        const auto forbidden = motion_detail::expandedBounds(
            directive.conflict.minimum(), directive.conflict.maximum(), margin);
        if (!forbidden)
            return {NeighborStatus::numericRange, {}};
        if (forbidden->classify(*directive.waitingPoint) != PointRelation::outside)
            return {NeighborStatus::invalidInput, {}};
    }

    std::size_t blockers{};
    if (directive.released) {
        const auto maximumSpeed = bounds.maximumActorSpeed;
        const auto duration = settings.clearanceHorizon;
        const auto travel = mul({maximumSpeed, maximumSpeed}, {duration, duration});
        const auto query = motion_detail::peerQueryBounds(
            directive.conflict.minimum(), directive.conflict.maximum(), 0, travel, bounds);
        if (!query)
            return {NeighborStatus::numericRange, {}};
        // An empty output requests only the complete count. O(1) caller
        // memory, no index array or allocation. The provider charges the
        // spatial query and fails on incomplete coverage or work.
        const auto result = source->query(
            {description.revision, description.frame, self.time, *query, self.body}, {}, work);
        if (work.exhausted())
            return {NeighborStatus::workLimit, {}};
        if (result.status == NeighborStatus::ready && result.count == 0
            && result.requiredCount == 0)
            return {NeighborStatus::ready, YieldPreference{YieldAction::resume, {}, 0}};
        if (result.status != NeighborStatus::outputLimit)
            return {result.status == NeighborStatus::ready ? NeighborStatus::invalidInput
                                                           : result.status,
                    {}};
        if (result.requiredCount == 0)
            return {NeighborStatus::invalidInput, {}};
        blockers = result.requiredCount;
    }
    if (!directive.waitingPoint)
        return hold(blockers);
    const auto distance = (*directive.waitingPoint - self.state.position).length();
    if (!std::isfinite(distance))
        return {NeighborStatus::numericRange, {}};
    if (distance <= settings.holdRadius)
        return hold(blockers);
    SteeringComposition steering{};
    steering.linear = steeringAlgorithms::arrive;
    steering.target.position = *directive.waitingPoint;
    const auto action =
        directive.mode == YieldMode::giveWay ? YieldAction::giveWay : YieldAction::approach;
    return {NeighborStatus::ready, YieldPreference{action, steering, blockers}};
}
} // namespace rgn

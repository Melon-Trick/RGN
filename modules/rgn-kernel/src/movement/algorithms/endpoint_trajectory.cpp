// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/endpoint_trajectory.h>
#include <new>

namespace rgn {
EndpointTrajectory::EndpointTrajectory(const MovementState& initial,
                                       MovementState terminal,
                                       double duration,
                                       WorkContext& context) noexcept
    : initial_(initial), terminal_(terminal), duration_(duration), context_(context) {}
double EndpointTrajectory::duration() const noexcept {
    return duration_;
}
MovementSampleResult EndpointTrajectory::sample(double elapsed) {
    // O(1) time/stack, no work debit or host call. Coordinated endpoint checks
    // already charge their two samples. No retained model or trajectory is made.
    if (elapsed != 0 && elapsed != duration_)
        return {MovementStatus::unsupported, {}};
    const auto& endpoint = elapsed == 0 ? initial_ : terminal_;
    return {MovementStatus::ready,
            {endpoint.position,
             endpoint.velocity,
             {},
             endpoint.hostState,
             MovementSampleContact{endpoint.support}}};
}
MovementBoundsResult EndpointTrajectory::bounds(double begin, double end) {
    // O(1) native work/stack per query, excluding host enclosure and allocation
    // costs. O(1) view state, no allocation/authority/grant. The caller keeps
    // states/context alive; all host work shares this original cumulative grant.
    if (!context_.work.consume(1))
        return {MovementStatus::workLimit, {}};
    try {
        auto result = enclose(begin, end, context_);
        if (context_.work.exhausted())
            return {MovementStatus::workLimit, {}};
        if (result.status != MovementStatus::ready)
            return result;
        if (!result.bounds
            || (begin == 0 && result.bounds->classify(initial_.position) == PointRelation::outside)
            || (end == duration_
                && result.bounds->classify(terminal_.position) == PointRelation::outside))
            return {MovementStatus::callbackFailure, {}};
        return result;
    } catch (const std::bad_alloc&) {
        return {MovementStatus::allocationFailure, {}};
    } catch (...) {
        return {MovementStatus::callbackFailure, {}};
    }
}
}

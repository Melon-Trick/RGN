// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/field_observation.h"
#include "../../../planning/source_status.h"

namespace rgn {
namespace {
SteeringStatus fieldStatus(SearchStatus status) noexcept {
    switch (status) {
        case SearchStatus::noPath:
        case SearchStatus::missingData:
            return SteeringStatus::missingFieldSample;
        case SearchStatus::stale:
            return SteeringStatus::staleTarget;
        case SearchStatus::workLimit:
            return SteeringStatus::workLimit;
        case SearchStatus::memoryLimit:
            return SteeringStatus::memoryLimit;
        case SearchStatus::allocationFailure:
            return SteeringStatus::allocationFailure;
        case SearchStatus::callbackFailure:
            return SteeringStatus::callbackFailure;
        case SearchStatus::numericRange:
            return SteeringStatus::numericRange;
        case SearchStatus::unsupported:
            return SteeringStatus::undefinedDirection;
        default:
            return SteeringStatus::invalidInput;
    }
}
}

SteeringFieldResult followFlowField(const DestinationField& field,
                                    const MovementSearchGraph& graph,
                                    const SteeringFlowLocation& location,
                                    const SteeringFieldObservation& current,
                                    double speed,
                                    WorkContext& context) {
    using namespace steering_detail;
    const auto status = checkFieldObservation(location.observed, current, context.work);
    if (status != SteeringStatus::ready)
        return {status, {}};
    if (!std::isfinite(speed) || speed < 0)
        return {SteeringStatus::invalidSettings, {}};
    if (graph.revision() != current.epoch.guide || graph.worldRevision() != current.body.source)
        return {SteeringStatus::staleTarget, {}};
    const auto step = field.lookup(location.state, current.epoch.guide, context.work);
    if (step.status != SearchStatus::found)
        return {fieldStatus(step.status), {}};
    if (!step.step)
        return fieldVelocity({}, current.epoch.steering);
    const auto action = graph.describe(step.step->action, context);
    if (action.status != SearchSourceStatus::ready)
        return {fieldStatus(search_detail::queryStatus(action.status)), {}};
    if (!action.transition || action.transition->from != location.state
        || action.transition->target != step.step->target)
        return {SteeringStatus::invalidInput, {}};
    // O(1) arithmetic and scratch after the logarithmic lookup and one
    // action description. Source callback costs and quota are separate.
    const auto offset =
        action.transition->request.terminal.position - action.transition->request.initial.position;
    if (!offset.finite())
        return {SteeringStatus::numericRange, {}};
    const auto direction = offset.unit();
    if (!direction)
        return {SteeringStatus::undefinedDirection, {}};
    return fieldVelocity(*direction * speed, current.epoch.steering);
}
} // namespace rgn

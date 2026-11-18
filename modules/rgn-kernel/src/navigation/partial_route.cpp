// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "detail/partial_route.h"
#include "../movement/attempt.h"
#include <cmath>

namespace rgn::navigation_detail {
bool allowsPartialRoute(NavigationPartialMode mode, SearchStatus cause) noexcept {
    using Mode = NavigationPartialMode;
    return (cause == SearchStatus::noPath && (mode == Mode::disconnected || mode == Mode::either))
           || (cause == SearchStatus::missingData
               && (mode == Mode::missingData || mode == Mode::either));
}

MovementStatus checkStationaryHold(const MovementModel& model,
                                   const MovementCandidate& candidate,
                                   MovementWorld& world,
                                   MovementChecks checks,
                                   WorkContext& context) {
    const auto& hold = candidate.request();
    const auto& program = candidate.program();
    if (hold.initial != hold.terminal || hold.initial.velocity != Vec3{}
        || program.initialVelocityChange != Vec3{} || program.terminalVelocityChange != Vec3{}
        || (hold.initial.support && program.contact != MovementContact::continuousSupport))
        return MovementStatus::refused;
    // A singleton conservative enclosure proves zero translation over the
    // whole phase. O(1) local storage/work excluding the bounded model call.
    // Whole-body collision/contact/pose validation remains with preparation.
    QuotaResource quota(checks.maximumBytes, context.memory);
    WorkContext bounded{context.work, quota};
    movement_detail::Attempt attempt(
        model, world, bounded, quota, candidate.sourceRevision(), candidate.modelRevision());
    movement_detail::Trajectory trajectory(attempt, candidate);
    const auto bound = trajectory.bounds(0, hold.duration);
    if (bound.status != MovementStatus::ready)
        return bound.status;
    return bound.bounds->minimum() == hold.initial.position
                   && bound.bounds->maximum() == hold.initial.position
               ? MovementStatus::ready
               : MovementStatus::refused;
}

PartialRouteSelector::PartialRouteSelector(MovementSource& source,
                                           MovementWorld& world,
                                           const MovementSequenceRequest& request,
                                           const NavigationPartialSettings& settings,
                                           MovementChecks checks,
                                           std::size_t maximumScratchBytes) noexcept
    : source_(source), world_(world), request_(request), settings_(settings), checks_(checks),
      maximumScratchBytes_(maximumScratchBytes),
      initialDistance_((request.terminal.position - request.initial.position).length()) {}

SearchPrefixScore PartialRouteSelector::score(SearchState id, WorkContext& context) {
    scored_.reset();
    QuotaResource scratch(maximumScratchBytes_, context.memory);
    WorkContext bounded{context.work, scratch};
    const auto result = source_.state(id, bounded);
    if (scratch.exhausted())
        return {SearchSourceStatus::memoryLimit, {}};
    if (scratch.allocationFailed())
        return {SearchSourceStatus::allocationFailure, {}};
    if (result.status != SearchSourceStatus::ready)
        return {result.status, {}};
    if (!result.state || !result.state->position.finite() || !result.state->velocity.finite())
        return {SearchSourceStatus::invalid, {}};
    if (result.state->velocity != Vec3{} || *result.state == request_.terminal)
        return {SearchSourceStatus::ready, {}};
    const auto distance = (request_.terminal.position - result.state->position).length();
    if (!std::isfinite(initialDistance_) || !std::isfinite(distance))
        return {SearchSourceStatus::numericRange, {}};
    if (distance >= initialDistance_ || initialDistance_ - distance < settings_.minimumProgress)
        return {SearchSourceStatus::ready, {}};
    scored_ = id;
    state_ = *result.state;
    return {SearchSourceStatus::ready, distance};
}

SearchPrefixAdmission PartialRouteSelector::admit(SearchState id, WorkContext& context) {
    if (scored_ != id)
        return {SearchSourceStatus::invalid, false};
    QuotaResource scratch(maximumScratchBytes_, context.memory);
    const auto prepared = prepareMovement(*settings_.hold,
                                          {state_, state_, request_.body, settings_.holdDuration},
                                          world_,
                                          checks_,
                                          context.work,
                                          scratch);
    WorkContext bounded{context.work, scratch};
    auto status = prepared.status;
    if (status == MovementStatus::ready)
        status =
            checkStationaryHold(*settings_.hold, *prepared.candidate, world_, checks_, bounded);
    if (scratch.exhausted())
        return {SearchSourceStatus::memoryLimit, false};
    if (scratch.allocationFailed())
        return {SearchSourceStatus::allocationFailure, false};
    if (status == MovementStatus::refused || status == MovementStatus::unsupported
        || status == MovementStatus::missingData)
        return {SearchSourceStatus::ready, false};
    if (status != MovementStatus::ready)
        return {movementSourceStatus(status), false};
    accepted_ = id;
    stop_ = state_;
    return {SearchSourceStatus::ready, true};
}

std::optional<MovementState> PartialRouteSelector::accepted(SearchState id) const noexcept {
    return accepted_ == id ? std::optional{stop_} : std::nullopt;
}
}

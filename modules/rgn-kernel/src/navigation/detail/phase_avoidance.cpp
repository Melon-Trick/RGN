// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "phase_avoidance.h"
#include <rgn/movement/engagement.h>
#include <algorithm>
#include <cmath>

namespace rgn::navigation_detail {
AvoidanceFailure avoidanceFailure(avoidance_detail::OrcaPopulationStatus status) noexcept {
    using Status = avoidance_detail::OrcaPopulationStatus;
    switch (status) {
        case Status::stale:
            return {MovementStatus::stale};
        case Status::workLimit:
            return {MovementStatus::workLimit};
        case Status::numericRange:
            return {MovementStatus::numericRange};
        case Status::neighborLimit:
            return {MovementStatus::phaseLimit};
        case Status::missingCoverage:
        case Status::notSeparated:
            return {MovementStatus::unsupported, MovementRefusal::coverage};
        case Status::noCandidate:
            return {MovementStatus::refused, MovementRefusal::velocity};
        default:
            return {MovementStatus::invalidInput};
    }
}

bool validPhaseAvoidance(const AvoidancePhaseSettings& settings) noexcept {
    return settings.frame.identity && settings.frame.revision
           && std::isfinite(settings.trackingError) && settings.trackingError >= 0;
}

std::size_t PhaseAvoidance::capacity() const noexcept {
    // Called only after exact observation matching established a self index.
    return std::min(settings.maximumNeighbors,
                    input.population.source()->observations().size() - 1);
}

MovementStatus PhaseAvoidance::validatePermit(double duration, WorkBudget& work) const noexcept {
    const auto* permit = input.permit;
    if (input.commitments.empty())
        return permit ? MovementStatus::invalidInput : MovementStatus::ready;
    if (!permit)
        return MovementStatus::missingData;
    if (!permit->revision.identity || !permit->revision.revision
        || permit->peers.size() != input.commitments.size())
        return MovementStatus::invalidInput;
    const auto& source = input.population.source()->description();
    if (permit->population != source.revision || permit->frame != source.frame
        || permit->body.value != observation.body.value
        || permit->observationVersion != observation.version
        || permit->sampledAt != observation.time || permit->duration != duration)
        return MovementStatus::stale;
    // Compare C borrowed peers in O(C) charged work and O(1) scratch.
    for (std::size_t i = 0; i < permit->peers.size(); ++i) {
        if (!work.consume(1))
            return MovementStatus::workLimit;
        const auto& peer = permit->peers[i];
        const auto& commitment = input.commitments[i];
        const auto& applied = commitment.engagement.observation();
        if (peer.body.value != applied.body.value || peer.execution != applied.owner
            || peer.observationVersion != applied.version
            || peer.receiptSequence != commitment.engagement.receiptSequence()
            || peer.trackingError != commitment.trackingError
            || peer.contingency != commitment.contingencyRevision())
            return MovementStatus::stale;
    }
    return MovementStatus::ready;
}

AvoidanceFailure PhaseAvoidance::preflight(double duration, WorkBudget& work) const noexcept {
    if (!work.consume(1))
        return {MovementStatus::workLimit};
    const auto matched =
        avoidance_detail::matchAvoidanceObservation(input, settings.frame, observation);
    if (matched != MovementStatus::ready)
        return {matched};
    if (input.velocityPlane && !avoidance_detail::validVelocityPlane(*input.velocityPlane))
        return {MovementStatus::invalidInput};
    if (requiresHull && !input.selfHullCoversPhase)
        return {MovementStatus::unsupported, MovementRefusal::coverage};
    if (duration > input.population.settings().horizon)
        return {MovementStatus::unsupported, MovementRefusal::duration};
    if (input.commitments.size() > capacity())
        return {MovementStatus::phaseLimit};
    const auto covered = avoidance_detail::validateAvoidanceCommitments(input, duration, work);
    if (covered != MovementStatus::ready)
        return {covered,
                covered == MovementStatus::unsupported ? MovementRefusal::duration
                                                       : MovementRefusal::none};
    return {validatePermit(duration, work)};
}

avoidance_detail::OrcaConstraints
PhaseAvoidance::constrain(Vec3 preferred,
                          double maximumSpeed,
                          std::pmr::vector<avoidance_detail::VelocityPlane>& planes,
                          WorkContext& context) const {
    const auto limit = capacity();
    if (!context.work.consume(limit))
        return {avoidance_detail::OrcaPopulationStatus::workLimit, 0, 0, {}};
    std::pmr::vector<std::size_t> indices(limit, &context.memory);
    planes.resize(limit);
    return avoidance_detail::constrainOrca(input.population,
                                           {input.population.source()->description().revision,
                                            settings.frame,
                                            observation.time,
                                            input.selfIndex,
                                            preferred,
                                            maximumSpeed,
                                            {}},
                                           indices,
                                           planes,
                                           context.work,
                                           input.commitments);
}

avoidance_detail::VelocityReach
PhaseAvoidance::reach(double acceleration, double duration, double tolerance) const noexcept {
    return {observation.state.velocity, acceleration * duration, tolerance};
}

MovementBodyCheck PhaseAvoidance::verify(const MovementCandidate& candidate,
                                         MovementTrajectory& trajectory,
                                         WorkContext& work) const {
    const auto finish = [&](MovementStatus status,
                            MovementRefusal refusal = MovementRefusal::none) {
        return MovementBodyCheck{
            status, refusal, MovementCoverage::wholeMovement, candidate.sourceRevision()};
    };
    if (requiresHull && !input.selfHullCoversPhase)
        return finish(MovementStatus::unsupported, MovementRefusal::coverage);
    const auto matched =
        avoidance_detail::matchAvoidanceObservation(input, settings.frame, observation);
    if (matched != MovementStatus::ready)
        return finish(matched);
    if (input.velocityPlane) {
        if (!work.work.consume(1))
            return finish(MovementStatus::workLimit);
        const auto planar = avoidance_detail::certifyVelocityPlane(
            *input.velocityPlane, candidate.request().terminal.velocity);
        if (!planar)
            return finish(MovementStatus::numericRange);
        if (!*planar)
            return finish(MovementStatus::refused, MovementRefusal::velocity);
    }
    const auto limit = capacity();
    if (input.commitments.size() > limit)
        return finish(MovementStatus::phaseLimit);
    const auto admitted = validatePermit(trajectory.duration(), work.work);
    if (admitted != MovementStatus::ready)
        return finish(admitted);
    if (!work.work.consume(limit))
        return finish(MovementStatus::workLimit);
    std::pmr::vector<std::size_t> indices(limit, &work.memory);
    return avoidance_detail::verifyAvoidancePhase(
        input.population,
        {input.population.source()->description().revision,
         settings.frame,
         input.selfIndex,
         settings.trackingError,
         settings.maximumSubdivision},
        observation,
        candidate,
        trajectory,
        indices,
        work,
        input.commitments);
}
} // namespace rgn::navigation_detail

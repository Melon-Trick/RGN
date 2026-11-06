// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/guide_recovery.h"
#include "../detail/phase_world.h"
#include "../phase_semantics.h"
#include <algorithm>
#include <cmath>

namespace rgn::navigation_detail {
PreparedGuideRecovery prepareGuideRecovery(const MovementSequence& guide,
                                           std::size_t first,
                                           const MovementObservation& observation,
                                           const MovementPhasePolicy& policy,
                                           GuideRecoveryLimits limits,
                                           MovementWorld& world,
                                           MovementChecks checks,
                                           WorkBudget& work,
                                           std::pmr::memory_resource& memory) {
    const auto phases = guide.phases();
    PreparedGuideRecovery result{
        {MovementStatus::refused, MovementRefusal::endpoint, {}, {}}, first, 0};
    const auto fail = [&](MovementStatus status) {
        result.movement = {status, MovementRefusal::none, {}, {}};
        return result;
    };
    if (!first || first >= phases.size() || !std::isfinite(limits.maximumCost)
        || limits.maximumCost < 0)
        return fail(MovementStatus::invalidSettings);
    const auto policyRevision = policy.revision();
    const auto end = first + std::min(limits.maximumPhases, phases.size() - first);
    // Up to W resident phases are scanned once. Permission lookups and each
    // physical attempt spend the same work grant. Only one attempt's scratch
    // and one candidate are live, with no copied guide or search frontier.
    for (auto i = first; i < end; ++i) {
        if (!work.consume(1))
            return fail(MovementStatus::workLimit);
        const auto& previous = phases[i - 1];
        const auto& phase = phases[i];
        if (world.revision() != guide.sourceRevision() || policy.revision() != policyRevision
            || previous.model->revision() != previous.candidate.modelRevision()
            || phase.model->revision() != phase.candidate.modelRevision())
            return fail(MovementStatus::stale);
        if (!detail::editableSteeringPose(phases, i - 1))
            break;
        const auto& endpoint = phase.candidate.request();
        const auto direction = (endpoint.terminal.position - endpoint.initial.position).unit();
        if (!direction)
            break; // Retain stationary phases and their timing.
        const auto permission = policy.permitRecovery(guide, i, work);
        if (permission == MovementStatus::refused || permission == MovementStatus::unsupported)
            break;
        if (permission != MovementStatus::ready)
            return fail(permission);
        const auto progress =
            dot(endpoint.terminal.position - observation.state.position, *direction);
        if (!std::isfinite(progress))
            return fail(MovementStatus::numericRange);
        if (progress < 0)
            continue;
        const auto duration = phase.end - phases[first].begin;
        if (!std::isfinite(duration) || duration <= 0)
            return fail(MovementStatus::numericRange);
        const MovementRequest request{
            observation.state, endpoint.terminal, observation.body, duration};
        const MovementPhaseContext context{guide, observation, i, false};
        PhaseWorld checked(world, policy, context, nullptr);
        result.movement = prepareMovement(*phase.model, request, checked, checks, work, memory);
        result.peakBytes = std::max(result.peakBytes, result.movement.statistics.peakBytes);
        if (result.movement.status == MovementStatus::ready) {
            if (!result.movement.candidate || policy.revision() != policyRevision
                || result.movement.candidate->modelRevision() != phase.candidate.modelRevision())
                return fail(MovementStatus::stale);
            if (!detail::preservesPhaseEvents(phase.candidate, *result.movement.candidate))
                return fail(MovementStatus::invalidInput);
            if (result.movement.candidate->program().cost <= limits.maximumCost) {
                result.targetPhase = i;
                return result;
            }
            result.movement = {MovementStatus::refused, MovementRefusal::capability, {}, {}};
        }
        if (result.movement.status != MovementStatus::refused
            && result.movement.status != MovementStatus::unsupported)
            return result;
    }
    return result;
}
} // namespace rgn::navigation_detail

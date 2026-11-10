// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/guide_recovery.h"
#include "../detail/phase_world.h"
#include "../phase_semantics.h"
#include <cmath>

namespace rgn::navigation_detail {
MovementPreparation preparePhaseRetarget(const MovementSequence& guide,
                                         std::size_t index,
                                         const MovementCandidate& active,
                                         double elapsed,
                                         const MovementObservation& observation,
                                         const MovementPhasePolicy& policy,
                                         double maximumCost,
                                         MovementWorld& world,
                                         MovementChecks checks,
                                         WorkBudget& work,
                                         std::pmr::memory_resource& memory) {
    const auto started = work.used();
    const auto failed = [&](MovementStatus status,
                            MovementRefusal refusal = MovementRefusal::none) {
        return MovementPreparation{status, refusal, {}, {work.used() - started, 0}};
    };
    const auto phases = guide.phases();
    if (index >= phases.size() || !std::isfinite(elapsed) || elapsed < 0
        || elapsed >= active.request().duration || !std::isfinite(maximumCost) || maximumCost < 0)
        return failed(MovementStatus::invalidInput);
    if (!work.consume(1))
        return failed(MovementStatus::workLimit);
    const auto& phase = phases[index];
    const auto revision = policy.revision();
    if (world.revision() != guide.sourceRevision() || active.sourceRevision() != world.revision()
        || active.modelRevision() != phase.model->revision())
        return failed(MovementStatus::stale);
    const auto permission = policy.permitRetarget(guide, index, work);
    if (permission != MovementStatus::ready)
        return failed(permission);
    const auto& program = active.program();
    if (program.initialVelocityChange != Vec3{} || program.terminalVelocityChange != Vec3{}
        || program.contact == MovementContact::takeoffAndLanding
        || active.request().initial.hostState != active.request().terminal.hostState
        || active.request().initial.support != active.request().terminal.support
        || observation.state.hostState != active.request().terminal.hostState
        || observation.state.support != active.request().terminal.support
        || phase.model->passiveTranslation())
        return failed(MovementStatus::unsupported, MovementRefusal::capability);
    // One bounded suffix attempt, O(1) retained metadata, no guide copy or
    // search. Indexed policy checks and model/world/trajectory scratch/work
    // remain separately bounded by the same cumulative grant and checks.
    const MovementRequest request{observation.state,
                                  active.request().terminal,
                                  observation.body,
                                  active.request().duration - elapsed};
    const MovementPhaseContext context{guide, observation, index, false};
    PhaseWorld checked(world, policy, context, nullptr);
    auto result = prepareMovement(*phase.model, request, checked, checks, work, memory);
    result.statistics.work = work.used() - started;
    if (result.status != MovementStatus::ready)
        return result;
    if (world.revision() != guide.sourceRevision() || policy.revision() != revision
        || phase.model->revision() != active.modelRevision()) {
        result.status = MovementStatus::stale;
    } else if (!result.candidate || !detail::preservesPhaseEvents(active, *result.candidate)
               || !phase.model->permitsRetarget(active, elapsed, *result.candidate)) {
        result.status = MovementStatus::unsupported;
        result.refusal = MovementRefusal::capability;
    } else if (result.candidate->program().cost > maximumCost) {
        result.status = MovementStatus::refused;
        result.refusal = MovementRefusal::capability;
    }
    if (result.status != MovementStatus::ready)
        result.candidate.reset();
    return result;
}
} // namespace rgn::navigation_detail

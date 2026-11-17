// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/movement.h>
#include "attempt.h"
#include "detail/validation.h"
#include <cmath>

namespace rgn {
namespace {
bool valid(const MovementState& state) {
    return state.position.finite() && state.velocity.finite();
}
}

MovementBodyCheck movement_detail::checkedValidation(MovementTrajectory& trajectory,
                                                     MovementBodyCheck reported) {
    // The preparation lends one final trajectory type with a single base.
    // O(1) time and space on this path, excluding the host revision lookups.
    auto* prepared = dynamic_cast<Trajectory*>(&trajectory);
    const auto status = prepared ? prepared->status() : MovementStatus::invalidInput;
    if (status == MovementStatus::ready)
        return reported;
    return {status, MovementRefusal::none, {}, reported.source};
}

MovementPreparation prepareMovement(const MovementModel& model,
                                    const MovementRequest& request,
                                    MovementWorld& world,
                                    MovementChecks checks,
                                    WorkBudget& work,
                                    std::pmr::memory_resource& upstream) {
    MovementPreparation result{MovementStatus::invalidInput, MovementRefusal::none, {}, {}};
    const auto before = work.used();
    QuotaResource quota(checks.maximumBytes, upstream);
    // Standard attempt-local arena reclaims scratch even on exceptional paths.
    // The byte quota counts requested live upstream CHUNKS, including arena
    // overhead/growth; it is not a promise about payload bytes or process RSS.
    std::pmr::monotonic_buffer_resource scratch(&quota);
    WorkContext context{work, scratch};
    movement_detail::Attempt attempt(model, world, context, quota);
    const auto prepare = [&]() -> MovementStatus {
        if (!std::isfinite(checks.positionTolerance) || checks.positionTolerance < 0
            || !std::isfinite(checks.velocityTolerance) || checks.velocityTolerance < 0)
            return MovementStatus::invalidSettings;
        if (!valid(request.initial) || !valid(request.terminal) || !std::isfinite(request.duration)
            || request.duration <= 0)
            return MovementStatus::invalidInput;
        if (!work.consume(1))
            return attempt.status();
        const auto gravity = world.gravity();
        // A host lookup can advance the world before the model is entered.
        // This adds O(1) work and storage, excluding host revision lookups.
        if (const auto status = attempt.status(); status != MovementStatus::ready)
            return status;
        const auto prediction = model.predict(request, gravity, context);
        if (const auto status = attempt.status(); status != MovementStatus::ready)
            return status;
        result.refusal = prediction.refusal;
        if (prediction.status != MovementStatus::ready)
            return prediction.status;
        const auto& p = prediction.program;
        if (!p.initialVelocityChange.finite() || !p.terminalVelocityChange.finite()
            || !std::isfinite(p.cost) || p.cost < 0)
            return MovementStatus::numericRange;
        if (p.contact != MovementContact::continuousSupport
            && p.contact != MovementContact::endpointSupport
            && p.contact != MovementContact::takeoffAndLanding)
            return MovementStatus::invalidInput;
        if (prediction.refusal != MovementRefusal::none)
            return MovementStatus::invalidInput;

        MovementCandidate candidate(request, attempt.source, attempt.revision, p);
        movement_detail::Trajectory trajectory(attempt, candidate);
        const auto first = trajectory.sample(0), last = trajectory.sample(request.duration);
        const auto enclosure = trajectory.bounds(0, request.duration);
        if (attempt.status() != MovementStatus::ready)
            return attempt.status();
        const auto startVelocity = request.initial.velocity + p.initialVelocityChange;
        const auto endVelocity = request.terminal.velocity - p.terminalVelocityChange;
        if (!startVelocity.finite() || !endVelocity.finite())
            return MovementStatus::numericRange;
        if ((first.sample.position - request.initial.position).length() > checks.positionTolerance
            || (last.sample.position - request.terminal.position).length()
                   > checks.positionTolerance
            || (first.sample.velocity - startVelocity).length() > checks.velocityTolerance
            || (last.sample.velocity - endVelocity).length() > checks.velocityTolerance
            || first.sample.hostState != request.initial.hostState
            || last.sample.hostState != request.terminal.hostState
            || (first.sample.contact && first.sample.contact->support != request.initial.support)
            || (last.sample.contact && last.sample.contact->support != request.terminal.support)) {
            result.refusal = MovementRefusal::endpoint;
            return MovementStatus::refused;
        }
        if (enclosure.bounds->classify(first.sample.position) != PointRelation::inside
            || enclosure.bounds->classify(last.sample.position) != PointRelation::inside)
            return MovementStatus::invalidInput;
        if (!work.consume(1))
            return attempt.status();
        const auto checked = world.validate(candidate, trajectory, context);
        if (attempt.status() != MovementStatus::ready)
            return attempt.status();
        if (checked.source != attempt.source)
            return MovementStatus::stale;
        result.refusal = checked.refusal;
        if (checked.status != MovementStatus::ready)
            return checked.status;
        if (checked.coverage != MovementCoverage::wholeMovement) {
            result.refusal = MovementRefusal::coverage;
            return MovementStatus::unsupported;
        }
        if (checked.refusal != MovementRefusal::none)
            return MovementStatus::invalidInput;
        result.candidate = candidate;
        return MovementStatus::ready;
    };
    try {
        result.status = prepare();
    } catch (const std::bad_alloc&) {
        result.status = attempt.fail(MovementStatus::allocationFailure);
    } catch (...) {
        result.status = attempt.fail(MovementStatus::callbackFailure);
    }
    if (result.status != MovementStatus::ready)
        result.candidate.reset();
    if (result.status != MovementStatus::refused && result.status != MovementStatus::unsupported)
        result.refusal = MovementRefusal::none;
    result.statistics = {work.used() - before, quota.peak()};
    return result;
}
} // namespace rgn

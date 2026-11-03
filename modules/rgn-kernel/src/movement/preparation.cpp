// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/movement.h>
#include "../support/quota_resource.h"
#include <cmath>

namespace rgn {
namespace {
bool valid(const MovementState& state) {
    return state.position.finite() && state.velocity.finite();
}
bool finite(const MovementSample& sample) {
    return sample.position.finite() && sample.velocity.finite() && sample.acceleration.finite();
}

// One synchronous attempt guard, shared by prediction and nested world queries.
// A host cannot erase an ignored sampler failure, exhausted credit or swallowed
// allocator exception by subsequently returning ready. Metadata must stay coherent.
class Attempt {
public:
    Attempt(const MovementModel& model, MovementWorld& world, WorkContext& context,
        detail::QuotaResource& quota)
        : model(model), world(world), context(context), quota_(quota),
          source(world.revision()), revision(model.revision()) {}

    MovementStatus status() {
        if (context.work.exhausted()) status_ = MovementStatus::workLimit;
        else if (quota_.exhausted()) status_ = MovementStatus::memoryLimit;
        else if (quota_.allocationFailed()) status_ = MovementStatus::allocationFailure;
        else if (model.revision() != revision || world.revision() != source) status_ = MovementStatus::stale;
        return status_;
    }
    MovementStatus fail(MovementStatus failure) {
        if (status_ == MovementStatus::ready) status_ = failure;
        return status();
    }
    const MovementModel& model;
    MovementWorld& world;
    WorkContext& context;
private:
    detail::QuotaResource& quota_;
public:
    const SourceRevision source, revision;
private:
    MovementStatus status_{MovementStatus::ready};
};

class Trajectory final : public MovementTrajectory {
public:
    Trajectory(Attempt& attempt, const MovementCandidate& candidate)
        : attempt_(attempt), candidate_(candidate) {}
    double duration() const noexcept override { return candidate_.request().duration; }
    MovementSampleResult sample(double time) override {
        if (attempt_.status() != MovementStatus::ready) return {attempt_.status(), {}};
        if (!std::isfinite(time) || time < 0 || time > duration())
            return {attempt_.fail(MovementStatus::invalidInput), {}};
        if (!attempt_.context.work.consume(1)) return {attempt_.status(), {}};
        try {
            auto result = attempt_.model.sample(candidate_, time, attempt_.context);
            if (result.status != MovementStatus::ready) attempt_.fail(result.status);
            else if (!finite(result.sample)) attempt_.fail(MovementStatus::numericRange);
            if (attempt_.status() != MovementStatus::ready) return {attempt_.status(), {}};
            return result;
        } catch (const std::bad_alloc&) {
            return {attempt_.fail(MovementStatus::allocationFailure), {}};
        } catch (...) {
            return {attempt_.fail(MovementStatus::callbackFailure), {}};
        }
    }
    MovementBoundsResult bounds(double begin, double end) override {
        if (attempt_.status() != MovementStatus::ready) return {attempt_.status(), {}};
        if (!std::isfinite(begin) || !std::isfinite(end) || begin < 0 || end < begin || end > duration())
            return {attempt_.fail(MovementStatus::invalidInput), {}};
        if (!attempt_.context.work.consume(1)) return {attempt_.status(), {}};
        try {
            auto result = attempt_.model.bounds(candidate_, begin, end, attempt_.context);
            if (result.status != MovementStatus::ready) attempt_.fail(result.status);
            else if (!result.bounds) attempt_.fail(MovementStatus::invalidInput);
            if (attempt_.status() != MovementStatus::ready) return {attempt_.status(), {}};
            return result;
        } catch (const std::bad_alloc&) {
            return {attempt_.fail(MovementStatus::allocationFailure), {}};
        } catch (...) {
            return {attempt_.fail(MovementStatus::callbackFailure), {}};
        }
    }
private:
    Attempt& attempt_;
    const MovementCandidate& candidate_;
};
}

MovementPreparation prepareMovement(const MovementModel& model, const MovementRequest& request,
    MovementWorld& world, MovementChecks checks, WorkBudget& work, std::pmr::memory_resource& upstream) {
    MovementPreparation result{MovementStatus::invalidInput, MovementRefusal::none, {}, {}};
    const auto before = work.used();
    detail::QuotaResource quota(checks.maximumBytes, upstream);
    // Standard attempt-local arena reclaims scratch even on exceptional paths.
    // The byte quota counts requested live upstream CHUNKS, including arena
    // overhead/growth; it is not a promise about payload bytes or process RSS.
    std::pmr::monotonic_buffer_resource scratch(&quota);
    WorkContext context{work, scratch};
    Attempt attempt(model, world, context, quota);
    const auto prepare = [&]() -> MovementStatus {
        if (!std::isfinite(checks.positionTolerance) || checks.positionTolerance < 0
            || !std::isfinite(checks.velocityTolerance) || checks.velocityTolerance < 0)
            return MovementStatus::invalidSettings;
        if (!valid(request.initial) || !valid(request.terminal)
            || !std::isfinite(request.duration) || request.duration <= 0) return MovementStatus::invalidInput;
        if (!work.consume(1)) return attempt.status();
        const auto prediction = model.predict(request, world.gravity(), context);
        if (attempt.status() != MovementStatus::ready) return attempt.status();
        result.refusal = prediction.refusal;
        if (prediction.status != MovementStatus::ready) return prediction.status;
        const auto& p = prediction.program;
        if (!p.initialVelocityChange.finite() || !p.terminalVelocityChange.finite()
            || !std::isfinite(p.cost) || p.cost < 0) return MovementStatus::numericRange;
        if (p.contact != MovementContact::continuousSupport && p.contact != MovementContact::endpointSupport
            && p.contact != MovementContact::takeoffAndLanding) return MovementStatus::invalidInput;
        if (prediction.refusal != MovementRefusal::none) return MovementStatus::invalidInput;

        MovementCandidate candidate(request, attempt.source, attempt.revision, p);
        Trajectory trajectory(attempt, candidate);
        const auto first = trajectory.sample(0), last = trajectory.sample(request.duration);
        const auto enclosure = trajectory.bounds(0, request.duration);
        if (attempt.status() != MovementStatus::ready) return attempt.status();
        const auto startVelocity = request.initial.velocity + p.initialVelocityChange;
        const auto endVelocity = request.terminal.velocity - p.terminalVelocityChange;
        if (!startVelocity.finite() || !endVelocity.finite()) return MovementStatus::numericRange;
        if ((first.sample.position - request.initial.position).length() > checks.positionTolerance
            || (last.sample.position - request.terminal.position).length() > checks.positionTolerance
            || (first.sample.velocity - startVelocity).length() > checks.velocityTolerance
            || (last.sample.velocity - endVelocity).length() > checks.velocityTolerance
            || first.sample.hostState != request.initial.hostState || last.sample.hostState != request.terminal.hostState) {
            result.refusal = MovementRefusal::endpoint;
            return MovementStatus::refused;
        }
        if (enclosure.bounds->classify(first.sample.position) != PointRelation::inside
            || enclosure.bounds->classify(last.sample.position) != PointRelation::inside) return MovementStatus::invalidInput;
        if (!work.consume(1)) return attempt.status();
        const auto checked = world.validate(candidate, trajectory, context);
        if (attempt.status() != MovementStatus::ready) return attempt.status();
        if (checked.source != attempt.source) return MovementStatus::stale;
        result.refusal = checked.refusal;
        if (checked.status != MovementStatus::ready) return checked.status;
        if (checked.coverage != MovementCoverage::wholeMovement) {
            result.refusal = MovementRefusal::coverage;
            return MovementStatus::unsupported;
        }
        if (checked.refusal != MovementRefusal::none) return MovementStatus::invalidInput;
        result.candidate = candidate;
        return MovementStatus::ready;
    };
    try { result.status = prepare(); }
    catch (const std::bad_alloc&) { result.status = attempt.fail(MovementStatus::allocationFailure); }
    catch (...) { result.status = attempt.fail(MovementStatus::callbackFailure); }
    if (result.status != MovementStatus::ready) result.candidate.reset();
    if (result.status != MovementStatus::refused && result.status != MovementStatus::unsupported)
        result.refusal = MovementRefusal::none;
    result.statistics = {work.used() - before, quota.peak()};
    return result;
}
} // namespace rgn

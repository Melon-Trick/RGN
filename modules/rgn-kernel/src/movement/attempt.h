// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>
#include <rgn/support/quota_resource.h>
#include <cmath>

namespace rgn::movement_detail {
inline bool finite(const MovementSample& sample) {
    return sample.position.finite() && sample.velocity.finite() && sample.acceleration.finite();
}
// One synchronous attempt guard, shared by prediction and nested world queries.
// A host cannot erase an ignored sampler failure, exhausted credit or swallowed
// allocator exception by subsequently returning ready. Metadata must stay coherent.
class Attempt {
public:
    Attempt(const MovementModel& model,
            MovementWorld& world,
            WorkContext& context,
            QuotaResource& quota)
        : Attempt(model, world, context, quota, world.revision(), model.revision()) {}
    Attempt(const MovementModel& model,
            MovementWorld& world,
            WorkContext& context,
            QuotaResource& quota,
            SourceRevision source,
            SourceRevision revision)
        : Attempt(model, world, context, source, revision, &quota) {}
    Attempt(const MovementModel& model,
            MovementWorld& world,
            WorkContext& context,
            SourceRevision source,
            SourceRevision revision,
            QuotaResource* quota = nullptr)
        : model(model), world(world), context(context), quota_(quota), source(source),
          revision(revision) {}

    MovementStatus status() {
        if (context.work.exhausted())
            status_ = MovementStatus::workLimit;
        else if (quota_ && quota_->exhausted())
            status_ = MovementStatus::memoryLimit;
        else if (quota_ && quota_->allocationFailed())
            status_ = MovementStatus::allocationFailure;
        else if (model.revision() != revision || world.revision() != source)
            status_ = MovementStatus::stale;
        return status_;
    }
    MovementStatus fail(MovementStatus failure) {
        if (status_ == MovementStatus::ready)
            status_ = failure;
        return status();
    }
    const MovementModel& model;
    MovementWorld& world;
    WorkContext& context;

private:
    QuotaResource* quota_;

public:
    const SourceRevision source, revision;

private:
    MovementStatus status_{MovementStatus::ready};
};

class Trajectory final : public MovementTrajectory {
public:
    Trajectory(Attempt& attempt, const MovementCandidate& candidate)
        : attempt_(attempt), candidate_(candidate) {}
    MovementStatus status() {
        return attempt_.status();
    }
    double duration() const noexcept override {
        return candidate_.request().duration;
    }
    MovementSampleResult sample(double time) override {
        if (attempt_.status() != MovementStatus::ready)
            return {attempt_.status(), {}};
        if (!std::isfinite(time) || time < 0 || time > duration())
            return {attempt_.fail(MovementStatus::invalidInput), {}};
        if (!attempt_.context.work.consume(1))
            return {attempt_.status(), {}};
        try {
            auto result =
                attempt_.model.sampleInWorld(candidate_, time, attempt_.world, attempt_.context);
            if (result.status != MovementStatus::ready)
                attempt_.fail(result.status);
            else if (!finite(result.sample))
                attempt_.fail(MovementStatus::numericRange);
            if (attempt_.status() != MovementStatus::ready)
                return {attempt_.status(), {}};
            return result;
        } catch (const QuotaResource::LimitExceeded&) {
            return {attempt_.fail(MovementStatus::memoryLimit), {}};
        } catch (const std::bad_alloc&) {
            return {attempt_.fail(MovementStatus::allocationFailure), {}};
        } catch (...) {
            return {attempt_.fail(MovementStatus::callbackFailure), {}};
        }
    }
    MovementBoundsResult bounds(double begin, double end) override {
        if (attempt_.status() != MovementStatus::ready)
            return {attempt_.status(), {}};
        if (!std::isfinite(begin) || !std::isfinite(end) || begin < 0 || end < begin
            || end > duration())
            return {attempt_.fail(MovementStatus::invalidInput), {}};
        if (!attempt_.context.work.consume(1))
            return {attempt_.status(), {}};
        try {
            auto result = attempt_.model.bounds(candidate_, begin, end, attempt_.context);
            if (result.status != MovementStatus::ready)
                attempt_.fail(result.status);
            else if (!result.bounds)
                attempt_.fail(MovementStatus::invalidInput);
            if (attempt_.status() != MovementStatus::ready)
                return {attempt_.status(), {}};
            return result;
        } catch (const QuotaResource::LimitExceeded&) {
            return {attempt_.fail(MovementStatus::memoryLimit), {}};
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
} // namespace rgn::movement_detail

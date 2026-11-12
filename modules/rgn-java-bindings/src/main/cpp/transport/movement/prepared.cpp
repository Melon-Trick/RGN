// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "model.h"
#include "trajectory.h"
#include "wire.h"
#include "../host_movement.h"
#include "../plan.h"
#include "../steering_phase_host.h"
#include <limits>

using namespace rgn;
using namespace rgn_java;
namespace {
class CallbackMovementWorld final : public MovementWorld {
public:
    explicit CallbackMovementWorld(const RgnMovementWorldHost& host) noexcept
        : host_(host), pose_(host.pose ? std::optional{*host.pose} : std::nullopt) {
        host_.pose = nullptr;
    }
    void reset() noexcept {
        failure_ = MovementStatus::ready;
        check_ = {};
    }
    RgnMovementCheck bodyCheck() const noexcept {
        return check_;
    }
    MovementStatus outcome(MovementStatus status) const noexcept {
        if (status == MovementStatus::workLimit || status == MovementStatus::memoryLimit
            || status == MovementStatus::allocationFailure)
            return status;
        return failure_ == MovementStatus::ready ? status : failure_;
    }
    SourceRevision revision() const noexcept override {
        RgnRevision source{};
        RgnVec3 gravity{};
        read(source, gravity);
        return rgn_java::revision(source);
    }
    Vec3 gravity() const noexcept override {
        RgnRevision source{};
        RgnVec3 value{};
        read(source, value);
        return vector(value);
    }
    MovementPoseSample samplePose(SourceRevision model,
                                  const MovementRequest& request,
                                  double time,
                                  WorkContext& context) override {
        if (failure_ != MovementStatus::ready)
            return {failure_, {}};
        return pose_ ? sampleHostPose(pose_->sample, pose_->user, model, request, time, context)
                     : MovementPoseSample{MovementStatus::unsupported, {}};
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& trajectory,
                               WorkContext& context) override {
        const auto failed = [&](MovementStatus status) {
            return MovementBodyCheck{status,
                                     MovementRefusal::none,
                                     MovementCoverage::endpoints,
                                     candidate.sourceRevision()};
        };
        if (failure_ != MovementStatus::ready)
            return failed(failure_);
        if (!context.work.consume(1))
            return failed(MovementStatus::workLimit);
        if (TrajectoryScope::busy())
            return failed(MovementStatus::callbackFailure);
        const TrajectoryScope scope(trajectory, candidate, candidate.sourceRevision(), context);
        if (!scope.token())
            return failed(MovementStatus::numericRange);
        const auto input = movement_wire::candidate(candidate);
        RgnMovementCheck output{};
        const auto dispatch =
            scope.outcome(host_.validate(host_.user, scope.token(), &input, &output));
        if (dispatch != rgnReady)
            return failed(movementCallbackStatus(dispatch));
        const auto detail = movement_wire::readDetail(output.detail);
        const auto refusal = movement_wire::readRefusal(output.refusal);
        if (!detail || !refusal || output.hasCheck != 1 || output.coverage > rgnMovementWhole)
            return failed(MovementStatus::invalidInput);
        check_ = output;
        return {*detail,
                *refusal,
                output.coverage == rgnMovementWhole ? MovementCoverage::wholeMovement
                                                    : MovementCoverage::endpoints,
                rgn_java::revision(output.source)};
    }

private:
    void read(RgnRevision& source, RgnVec3& gravity) const noexcept {
        if (failure_ != MovementStatus::ready)
            return;
        try {
            const auto status = host_.read(host_.user, &source, &gravity);
            if (status != rgnReady)
                failure_ = movementCallbackStatus(status);
            else if (!source.identity || !source.revision || !vector(gravity).finite())
                failure_ = MovementStatus::invalidInput;
        } catch (...) {
            failure_ = MovementStatus::callbackFailure;
        }
        if (failure_ != MovementStatus::ready) {
            source = {};
            gravity = {};
        }
    }
    RgnMovementWorldHost host_;
    std::optional<RgnSnapshotPoseHost> pose_;
    RgnMovementCheck check_{};
    mutable MovementStatus failure_{MovementStatus::ready};
};
}

struct RgnPreparedMovement {
    const std::thread::id owner = std::this_thread::get_id();
    std::shared_ptr<const MovementModel> model;
    MovementCandidate candidate;
    CallbackMovementWorld world;
    RgnMovementPreparationReport report;
};
namespace {
RgnStatus accessPrepared(const RgnPreparedMovement* value) noexcept {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!value)
        return rgnInvalid;
    return value->owner == std::this_thread::get_id() ? rgnReady : rgnWrongThread;
}
RgnStatus projected(MovementStatus status,
                    MovementRefusal refusal = MovementRefusal::none) noexcept {
    return status == MovementStatus::refused && refusal == MovementRefusal::collision
               ? rgnCollision
               : wire(status);
}
}

RgnStatus rgnPrepareMovement(const RgnMovementPreparationInput* input,
                             const RgnMovementWorldHost* host,
                             RgnPreparedMovement** output,
                             RgnMovementPreparationReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output || !report)
        return rgnInvalid;
    *output = nullptr;
    *report = {};
    if (!input || !host || !host->read || !host->validate || (host->pose && !host->pose->sample))
        return rgnInvalid;
    if (const auto status = access(input->model); status != rgnReady)
        return status;
    if (!valid(input->request.initial) || !valid(input->request.terminal)
        || input->scratchBytes > std::numeric_limits<std::size_t>::max())
        return rgnInvalid;
    report->handleBytes = sizeof(RgnPreparedMovement);
    if (input->maximumHandleBytes < report->handleBytes)
        return rgnMemoryLimit;
    const CallGuard guard;
    WorkBudget work(input->work);
    try {
        CallbackMovementWorld world(*host);
        // Metadata has no failure channel in MovementWorld's noexcept getters.
        // Reject an invalid initial snapshot before entering the kernel; later
        // latched failures also fence physical callbacks above. O(1), no grant reset.
        (void)world.revision();
        if (const auto status = world.outcome(MovementStatus::ready);
            status != MovementStatus::ready) {
            report->detail = movement_wire::detail(status);
            return projected(status);
        }
        const auto& request = input->request;
        auto prepared = prepareMovement(
            *input->model->model,
            {state(request.initial), state(request.terminal), {request.body}, request.duration},
            world,
            {static_cast<std::size_t>(input->scratchBytes),
             input->positionError,
             input->velocityError},
            work,
            *std::pmr::new_delete_resource());
        const auto status = world.outcome(prepared.status);
        report->detail = movement_wire::detail(status);
        report->bodyCheck = world.bodyCheck();
        report->refusal = status == prepared.status ? movement_wire::refusal(prepared.refusal)
                                                    : rgnMovementRefusalNone;
        report->work = prepared.statistics.work;
        report->peakBytes = prepared.statistics.peakBytes;
        if (status != MovementStatus::ready)
            return projected(status, prepared.refusal);
        if (!prepared.candidate)
            return rgnNativeFailure;
        // One fixed candidate, copied callbacks and shared model reference:
        // O(1) own time/storage, excluding native/host queries and allocation.
        // No graph, geometry, plan, scratch buffer or execution grant is retained.
        auto owner =
            std::make_unique<RgnPreparedMovement>(RgnPreparedMovement{std::this_thread::get_id(),
                                                                      input->model->model,
                                                                      *prepared.candidate,
                                                                      std::move(world),
                                                                      *report});
        owner->report.candidate = movement_wire::candidate(owner->candidate);
        owner->report.hasCandidate = 1;
        *report = owner->report;
        *output = owner.release();
        return rgnReady;
    } catch (const std::bad_alloc&) {
        report->detail = rgnTrajectoryAllocationFailure;
        return rgnAllocationFailure;
    } catch (...) {
        report->detail = rgnTrajectoryCallbackFailure;
        return rgnCallbackFailure;
    }
}
RgnStatus rgnPreparedMovementInspect(const RgnPreparedMovement* owner,
                                     RgnMovementPreparationReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = accessPrepared(owner); status != rgnReady)
        return status;
    *output = owner->report;
    return rgnReady;
}
RgnStatus rgnPreparedMovementSample(RgnPreparedMovement* owner,
                                    double elapsed,
                                    uint64_t maximumWork,
                                    uint64_t scratchBytes,
                                    RgnMovementSamplingReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = accessPrepared(owner); status != rgnReady)
        return status;
    if (scratchBytes > std::numeric_limits<std::size_t>::max())
        return rgnInvalid;
    const CallGuard guard;
    WorkBudget work(maximumWork);
    owner->world.reset();
    const auto sampled = sampleMovement(*owner->model,
                                        owner->candidate,
                                        elapsed,
                                        owner->world,
                                        static_cast<std::size_t>(scratchBytes),
                                        work,
                                        *std::pmr::new_delete_resource());
    const auto status = owner->world.outcome(sampled.status);
    output->detail = movement_wire::detail(status);
    output->work = sampled.statistics.work;
    output->peakBytes = sampled.statistics.peakBytes;
    if (status == MovementStatus::ready) {
        output->hasSample = 1;
        output->sample = movement_wire::sample(sampled.sample);
    }
    return projected(status);
}
RgnStatus rgnPreparedMovementBorrowCallbacks(const RgnPreparedMovement* owner) {
    if (const auto status = accessPrepared(owner); status != rgnReady)
        return status;
    const CallGuard guard;
    return borrowHostMovementCallbacks(*owner->model);
}
RgnStatus rgnPreparedMovementDestroy(RgnPreparedMovement* owner) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!owner)
        return rgnReady;
    if (const auto status = accessPrepared(owner); status != rgnReady)
        return status;
    const CallGuard guard;
    delete owner;
    return rgnReady;
}

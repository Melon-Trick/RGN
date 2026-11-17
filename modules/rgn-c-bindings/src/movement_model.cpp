// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "movement_model_handle.h"
#include "execution_boundary.h"
#include "movement_callback.h"
#include <rgn/support/shared_resource_allocator.h>
#include <algorithm>
#include <limits>
#include <utility>

namespace {
namespace wire = rgn_c::execution;
using rgn::MovementStatus;
using rgn_c::CallbackScope;
using rgn_c::MovementCallback;

class HostMovementModel final : public rgn::MovementModel {
public:
    HostMovementModel(rgn_c::HostState state, RgnExecutionModelHost host) noexcept
        : state_(std::move(state)), host_(host),
          revision_(wire::decodeExecutionSourceRevision(host.revision)) {}

    rgn::SourceRevision revision() const noexcept override {
        return revision_;
    }
    bool passiveTranslation() const noexcept override {
        return host_.passiveTranslation;
    }
    bool supportsAdvance(double begin, double end) const noexcept override {
        return owner_ == std::this_thread::get_id() && (!host_.advance || capability([&] {
                   return host_.advance(state_.get(), begin, end);
               }));
    }
    bool permitsRetarget(const rgn::MovementCandidate& active,
                         double elapsed,
                         const rgn::MovementCandidate& replacement) const noexcept override {
        if (!host_.retarget)
            return false;
        const auto current = wire::encode(active);
        const auto next = wire::encode(replacement);
        return capability([&] { return host_.retarget(state_.get(), &current, elapsed, &next); });
    }
    std::optional<rgn::MovementCubicReference>
    cubicReference(const rgn::MovementCandidate& candidate) const noexcept override {
        if (!host_.cubic)
            return {};
        const auto input = wire::encode(candidate);
        RgnExecutionCubicReference output;
        const auto nan = std::numeric_limits<double>::quiet_NaN();
        std::ranges::fill(output.controls, RgnExecutionVec3{nan, nan, nan});
        if (!capability([&] { return host_.cubic(state_.get(), &input, &output); }))
            return {};
        rgn::MovementCubicReference reference;
        std::ranges::transform(
            output.controls, reference.controls.begin(), wire::decodeExecutionVec3);
        const auto& request = candidate.request();
        if (!std::ranges::all_of(reference.controls, &rgn::Vec3::finite)
            || reference.controls.front() != rgn::Vec3{}
            || reference.controls.back() != request.terminal.position - request.initial.position)
            return {};
        return reference;
    }
    rgn::MovementPrediction predict(const rgn::MovementRequest& request,
                                    rgn::Vec3 gravity,
                                    rgn::WorkContext& context) const override {
        const auto input = wire::encode(request);
        MovementCallback operation{context};
        RgnExecutionMovementPrediction output{rgnExecutionMovementStatusCallbackFailure, {}, {}};
        return invoke<rgn::MovementPrediction>(
            operation,
            [&](auto token) {
                return host_.predict(state_.get(), token, &input, wire::encode(gravity), &output);
            },
            [&] {
                const auto status = wire::decodeExecutionMovementStatus(output.status);
                const auto refusal = wire::decodeExecutionMovementRefusal(output.refusal);
                if (status != MovementStatus::ready)
                    return rgn::MovementPrediction{status, refusal, {}};
                const auto program = wire::decodeExecutionMovementProgram(output.program);
                if (passiveTranslation()
                    && (program.initialVelocityChange != rgn::Vec3{}
                        || program.terminalVelocityChange != rgn::Vec3{}))
                    return rgn::MovementPrediction{MovementStatus::callbackFailure, {}, {}};
                return rgn::MovementPrediction{status, refusal, program};
            });
    }
    rgn::MovementSampleResult sample(const rgn::MovementCandidate& candidate,
                                     double elapsed,
                                     rgn::WorkContext& context) const override {
        return evaluate(candidate, elapsed, nullptr, context);
    }
    rgn::MovementSampleResult sampleInWorld(const rgn::MovementCandidate& candidate,
                                            double elapsed,
                                            rgn::MovementWorld& world,
                                            rgn::WorkContext& context) const override {
        return evaluate(candidate, elapsed, &world, context);
    }
    rgn::MovementBoundsResult bounds(const rgn::MovementCandidate& candidate,
                                     double begin,
                                     double end,
                                     rgn::WorkContext& context) const override {
        const auto input = wire::encode(candidate);
        MovementCallback operation{context};
        RgnExecutionBounds output{rgnExecutionMovementStatusCallbackFailure, false, {}};
        return invoke<rgn::MovementBoundsResult>(
            operation,
            [&](auto token) {
                return host_.bounds(state_.get(), token, &input, begin, end, &output);
            },
            [&] {
                const auto status = wire::decodeExecutionMovementStatus(output.status);
                if (status != MovementStatus::ready)
                    return rgn::MovementBoundsResult{status, {}};
                const auto enclosed =
                    output.present
                        ? rgn::Aabb::fromCorners(wire::decodeExecutionVec3(output.bounds.minimum),
                                                 wire::decodeExecutionVec3(output.bounds.maximum))
                        : std::nullopt;
                return rgn::MovementBoundsResult{
                    enclosed ? status : MovementStatus::callbackFailure, enclosed};
            });
    }

private:
    template <class Callback>
    bool capability(Callback call) const noexcept {
        if (owner_ != std::this_thread::get_id())
            return false;
        const CallbackScope scope;
        try {
            return call();
        } catch (...) {
            return false;
        }
    }

    template <class Result, class Dispatch, class Decode>
    Result invoke(MovementCallback& operation, Dispatch dispatch, Decode decode) const {
        // For one fixed-size request/result, conversion and scope lookup take
        // O(1) time/stack and retain zero bytes. Host callback work, nested
        // physical queries and scope identity CAS contention are separate.
        if (owner_ != std::this_thread::get_id())
            return failure<Result>(MovementStatus::callbackFailure);
        if (!operation.context.work.consume(1))
            return failure<Result>(MovementStatus::workLimit);
        const CallbackScope scope(operation);
        const auto accepted = scope.token() && dispatch(scope.token());
        if (operation.worldIssue != MovementStatus::ready)
            return failure<Result>(operation.worldIssue);
        if (operation.context.work.exhausted())
            return failure<Result>(MovementStatus::workLimit);
        if (accepted) {
            try {
                return decode();
            } catch (const std::invalid_argument&) {}
        }
        return failure<Result>(MovementStatus::callbackFailure);
    }

    template <class Result>
    static Result failure(MovementStatus status) noexcept {
        Result result{};
        result.status = status;
        return result;
    }

    rgn::MovementSampleResult evaluate(const rgn::MovementCandidate& candidate,
                                       double elapsed,
                                       rgn::MovementWorld* world,
                                       rgn::WorkContext& context) const {
        const auto input = wire::encode(candidate);
        MovementCallback operation{context, nullptr, world, &candidate};
        RgnExecutionMovementSampleResult output{rgnExecutionMovementStatusCallbackFailure, {}};
        return invoke<rgn::MovementSampleResult>(
            operation,
            [&](auto token) { return host_.sample(state_.get(), token, &input, elapsed, &output); },
            [&] {
                const auto status = wire::decodeExecutionMovementStatus(output.status);
                return rgn::MovementSampleResult{
                    status,
                    status == MovementStatus::ready
                        ? wire::decodeExecutionMovementSample(output.sample)
                        : rgn::MovementSample{}};
            });
    }

    const rgn_c::HostState state_;
    const RgnExecutionModelHost host_;
    const rgn::SourceRevision revision_;
    const std::thread::id owner_{std::this_thread::get_id()};
};

MovementStatus worldAccess(MovementCallback& operation) noexcept {
    if (operation.worldIssue != MovementStatus::ready)
        return operation.worldIssue;
    if (!operation.context.work.consume(1))
        return MovementStatus::workLimit;
    return operation.world->revision() == operation.candidate->sourceRevision()
               ? MovementStatus::ready
               : MovementStatus::stale;
}

MovementCallback* modelWorld(RgnExecutionScope token) noexcept {
    auto* operation = CallbackScope::find<MovementCallback>(token);
    return operation && operation->world && operation->candidate ? operation : nullptr;
}
} // namespace

RgnExecutionStatus rgnExecutionModelCreate(RgnExecutionModelHost host,
                                           std::size_t maximumBytes,
                                           RgnExecutionModelHandle** slot,
                                           RgnExecutionModelCreation* output) {
    if (host.state && !host.retire)
        return rgnExecutionInvalid;
    rgn_c::HostState state(host.state, {host.retire});
    if (CallbackScope::active())
        return rgnExecutionReentrant;
    if (!slot || *slot || !output || !host.predict || !host.sample || !host.bounds)
        return rgnExecutionInvalid;
    return rgn_c::call([&] {
        const auto publish = [&](MovementStatus status, std::size_t bytes = 0) {
            *output = {wire::encode(status), bytes};
            return rgnExecutionOk;
        };
        constexpr auto fixedBytes = sizeof(RgnExecutionModelHandle);
        if (maximumBytes < fixedBytes)
            return publish(MovementStatus::memoryLimit);
        try {
            // One fixed-size shared allocation per configured model. Catalogue
            // entries pin that allocation in O(1) time and bytes per reference.
            // Host state and the resource's bookkeeping are outside this quota.
            auto resource = std::make_shared<rgn::QuotaResource>(maximumBytes - fixedBytes,
                                                                 *std::pmr::new_delete_resource());
            auto model = std::allocate_shared<HostMovementModel>(
                rgn::SharedResourceAllocator<HostMovementModel>(resource), std::move(state), host);
            const auto retainedBytes = fixedBytes + resource->resident();
            *slot = new RgnExecutionModelHandle{std::move(model)};
            return publish(MovementStatus::ready, retainedBytes);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return publish(MovementStatus::memoryLimit);
        } catch (const std::bad_alloc&) {
            return publish(MovementStatus::allocationFailure);
        }
    });
}

RgnExecutionStatus rgnExecutionModelRelease(RgnExecutionModelHandle* owner) {
    return rgn_c::release(owner);
}

bool rgnExecutionModelWorldMetadata(RgnExecutionScope token,
                                    RgnExecutionSourceRevision* revision,
                                    RgnExecutionVec3* gravity) {
    auto* operation = modelWorld(token);
    if (!operation || !revision || !gravity)
        return false;
    operation->worldIssue = worldAccess(*operation);
    if (operation->worldIssue != MovementStatus::ready)
        return false;
    const auto force = operation->world->gravity();
    if (!force.finite()) {
        operation->worldIssue = MovementStatus::invalidInput;
        return false;
    }
    *revision = wire::encode(operation->candidate->sourceRevision());
    *gravity = wire::encode(force);
    return true;
}

bool rgnExecutionModelWorldPose(RgnExecutionScope token,
                                double elapsed,
                                RgnExecutionMovementPoseSample* output) {
    auto* operation = modelWorld(token);
    if (!operation || !output)
        return false;
    auto status = worldAccess(*operation);
    const auto& candidate = *operation->candidate;
    rgn::MovementPoseSample sample{status, {}};
    if (status == MovementStatus::ready) {
        if (!std::isfinite(elapsed) || elapsed < 0 || elapsed > candidate.request().duration)
            status = MovementStatus::invalidInput;
        else {
            try {
                const CallbackScope suspended;
                sample = operation->world->samplePose(
                    candidate.modelRevision(), candidate.request(), elapsed, operation->context);
                status = operation->world->revision() == candidate.sourceRevision()
                             ? sample.status
                             : MovementStatus::stale;
            } catch (const rgn::QuotaResource::LimitExceeded&) {
                status = MovementStatus::memoryLimit;
            } catch (const std::bad_alloc&) {
                status = MovementStatus::allocationFailure;
            } catch (...) {
                status = MovementStatus::callbackFailure;
            }
        }
    }
    operation->worldIssue = status;
    *output = {wire::encode(status), status == MovementStatus::ready ? sample.hostState : 0};
    return true;
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "probe.h"
#include <rgn/movement/movement_builder.h>
#include <cstddef>
#include <cstring>

namespace {
static_assert(sizeof(RgnProbeInput) == 48 && alignof(RgnProbeInput) == 8);
static_assert(offsetof(RgnProbeInput, workLimit) == 32 && offsetof(RgnProbeInput, body) == 40);
static_assert(sizeof(RgnProbeOutput) == 32 && alignof(RgnProbeOutput) == 8);
static_assert(offsetof(RgnProbeOutput, work) == 8 && offsetof(RgnProbeOutput, scratchPeak) == 16
              && offsetof(RgnProbeOutput, status) == 24
              && offsetof(RgnProbeOutput, validationCalls) == 28);

class ProbeWorld final : public rgn::MovementWorld {
public:
    ProbeWorld(RgnProbeValidate validate, void* context) : validate_(validate), context_(context) {}
    rgn::SourceRevision revision() const noexcept override {
        return {1, 1};
    }
    rgn::Vec3 gravity() const noexcept override {
        return {};
    }
    rgn::MovementBodyCheck validate(const rgn::MovementCandidate& candidate,
                                    rgn::MovementTrajectory& trajectory,
                                    rgn::WorkContext&) override {
        using enum rgn::MovementStatus;
        using enum rgn::MovementRefusal;
        const auto result = trajectory.bounds(0, trajectory.duration());
        auto status = result.status;
        auto refusal = none;
        if (status == ready && validate_) {
            ++validationCalls;
            const auto decision = validate_(context_,
                                            candidate.request().body.value,
                                            result.bounds->minimum().x,
                                            result.bounds->maximum().x);
            if (decision == 0) {
                status = refused;
                refusal = collision;
            } else if (decision != 1) {
                status = callbackFailure;
            }
        }
        return {status, refusal, rgn::MovementCoverage::wholeMovement, revision()};
    }
    uint32_t validationCalls{};

private:
    RgnProbeValidate validate_;
    void* context_;
};

int32_t wireStatus(rgn::MovementStatus status) noexcept {
    using enum rgn::MovementStatus;
    switch (status) {
        case ready:
            return rgnProbeReady;
        case refused:
            return rgnProbeRefused;
        case workLimit:
            return rgnProbeWorkLimit;
        case callbackFailure:
            return rgnProbeCallbackFailure;
        case invalidInput:
        case invalidSettings:
            return rgnProbeInvalid;
        default:
            return rgnProbeOther;
    }
}

RgnProbeOutput prepare(const RgnProbeInput& input, RgnProbeValidate validate, void* context) {
    ProbeWorld world(validate, context);
    const auto model =
        rgn::MovementBuilder()
            .kinematics(
                {input.maximumSpeed, input.maximumAcceleration, input.distance, input.duration},
                rgn::MovementMetric::spatial)
            .objective({1, 0, 0})
            .contacts(rgn::MovementContact::endpointSupport, rgn::EndpointSupport::any)
            .velocityTransfer(std::nullopt)
            .controlAcceleration(std::nullopt)
            .build(world.revision());
    if (!model.model)
        return {0, 0, 0, wireStatus(model.status), 0};
    const rgn::MovementRequest request{
        {}, {{input.distance, 0, 0}, {}, {}, 0}, {input.body}, input.duration};
    rgn::WorkBudget work(input.workLimit);
    const auto result = rgn::prepareMovement(
        *model.model, request, world, {0, 0, 0}, work, *std::pmr::get_default_resource());
    return {result.candidate ? result.candidate->program().cost : 0,
            result.statistics.work,
            result.statistics.peakBytes,
            wireStatus(result.status),
            world.validationCalls};
}

thread_local bool active{};
struct CallGuard {
    CallGuard() {
        active = true;
    }
    ~CallGuard() {
        active = false;
    }
};
} // namespace

int32_t rgnProbePrepare(const RgnProbeInput* input,
                        RgnProbeOutput* output,
                        uint32_t count,
                        RgnProbeValidate validate,
                        void* context) {
    if (active || (count != 0 && (!input || !output)))
        return -1;
    const CallGuard call;
    auto* requests = reinterpret_cast<const std::byte*>(input);
    auto* results = reinterpret_cast<std::byte*>(output);
    // O(count) records and O(1) temporary storage outside the bounded kernel
    // call. Read/write fixed object representations from foreign memory
    // without requiring the caller to have constructed C++ objects there.
    for (uint32_t index = 0; index < count; ++index) {
        RgnProbeInput request;
        std::memcpy(&request, requests, sizeof(request));
        RgnProbeOutput result;
        try {
            result = prepare(request, validate, context);
        } catch (...) {
            result = {0, 0, 0, rgnProbeOther, 0};
        }
        std::memcpy(results, &result, sizeof(result));
        requests += sizeof(request);
        results += sizeof(result);
    }
    return 0;
}

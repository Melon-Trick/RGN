// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "movement_world.h"
#include "execution_codec.h"
#include <utility>

namespace {
namespace wire = rgn_c::execution;

struct WorldCallback {
    rgn::WorkBudget& work;
    rgn::MovementTrajectory* trajectory{};
};

} // namespace

namespace rgn_c {
HostMovementWorld::HostMovementWorld(HostState state, const RgnExecutionHost& host) noexcept
    : state_(std::move(state)), validate_(host.validate), samplePose_(host.samplePose),
      revision_(wire::decodeExecutionSourceRevision(host.revision)),
      gravity_(wire::decodeExecutionVec3(host.gravity)) {}

rgn::SourceRevision HostMovementWorld::revision() const noexcept {
    return revision_;
}

rgn::Vec3 HostMovementWorld::gravity() const noexcept {
    return gravity_;
}

bool HostMovementWorld::update(rgn::SourceRevision revision, rgn::Vec3 gravity) noexcept {
    if (!gravity.finite() || (revision == revision_ && gravity != gravity_))
        return false;
    revision_ = revision;
    gravity_ = gravity;
    return true;
}

bool HostMovementWorld::samplesPose() const noexcept {
    return samplePose_ != nullptr;
}

rgn::MovementPoseSample HostMovementWorld::samplePose(rgn::SourceRevision model,
                                                      const rgn::MovementRequest& request,
                                                      double elapsed,
                                                      rgn::WorkContext& context) {
    if (!samplePose_)
        return {rgn::MovementStatus::unsupported, {}};
    WorldCallback operation{context.work};
    const CallbackScope scope(operation);
    const auto input = wire::encode(request);
    RgnExecutionMovementPoseSample result{rgnExecutionMovementStatusCallbackFailure, {}};
    if (!scope.token()
        || !samplePose_(state_.get(), scope.token(), wire::encode(model), &input, elapsed, &result))
        return {rgn::MovementStatus::callbackFailure, {}};
    return wire::decodeExecutionMovementPoseSample(result);
}

rgn::MovementBodyCheck HostMovementWorld::validate(const rgn::MovementCandidate& candidate,
                                                   rgn::MovementTrajectory& trajectory,
                                                   rgn::WorkContext& context) {
    WorldCallback operation{context.work, &trajectory};
    const CallbackScope scope(operation);
    const auto input = wire::encode(candidate);
    RgnExecutionMovementBodyCheck result{rgnExecutionMovementStatusCallbackFailure,
                                         rgnExecutionMovementRefusalNone,
                                         rgnExecutionMovementCoverageEndpoints,
                                         wire::encode(revision_)};
    if (!scope.token() || !validate_(state_.get(), scope.token(), &input, &result))
        return {rgn::MovementStatus::callbackFailure,
                rgn::MovementRefusal::none,
                rgn::MovementCoverage::endpoints,
                revision_};
    return wire::decodeExecutionMovementBodyCheck(result);
}
} // namespace rgn_c

bool rgnExecutionConsume(RgnExecutionScope token, std::uint64_t work) {
    const auto* context = rgn_c::CallbackScope::find<WorldCallback>(token);
    return context && context->work.consume(work);
}

bool rgnExecutionSample(RgnExecutionScope token,
                        double elapsed,
                        RgnExecutionMovementSampleResult* output) {
    const auto* context = rgn_c::CallbackScope::find<WorldCallback>(token);
    if (!context || !context->trajectory || !output)
        return false;
    *output = wire::encode(context->trajectory->sample(elapsed));
    return true;
}

bool rgnExecutionBoundsFor(RgnExecutionScope token,
                           double begin,
                           double end,
                           RgnExecutionBounds* output) {
    const auto* context = rgn_c::CallbackScope::find<WorldCallback>(token);
    if (!context || !context->trajectory || !output)
        return false;
    const auto result = context->trajectory->bounds(begin, end);
    *output = {wire::encode(result.status),
               result.bounds.has_value(),
               result.bounds ? wire::encode(*result.bounds) : RgnExecutionAabb{}};
    return true;
}

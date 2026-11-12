// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "trajectory.h"
#include "../plan.h"
#include <rgn/movement/anchor_boundary.h>
#include <rgn/support/quota_resource.h>
#include <cmath>
#include <limits>
#include <utility>

using namespace rgn;
using namespace rgn_java;
namespace {
thread_local TrajectoryScope* activeTrajectory{};
uint32_t detailCode(MovementStatus status) noexcept {
    switch (status) {
        case MovementStatus::ready:
            return rgnTrajectoryReady;
        case MovementStatus::refused:
            return rgnTrajectoryRefused;
        case MovementStatus::unsupported:
            return rgnTrajectoryUnsupported;
        case MovementStatus::invalidInput:
            return rgnTrajectoryInvalidInput;
        case MovementStatus::invalidSettings:
            return rgnTrajectoryInvalidSettings;
        case MovementStatus::stale:
            return rgnTrajectoryStale;
        case MovementStatus::workLimit:
            return rgnTrajectoryWorkLimit;
        case MovementStatus::memoryLimit:
            return rgnTrajectoryMemoryLimit;
        case MovementStatus::allocationFailure:
            return rgnTrajectoryAllocationFailure;
        case MovementStatus::callbackFailure:
            return rgnTrajectoryCallbackFailure;
        case MovementStatus::numericRange:
            return rgnTrajectoryNumericRange;
        case MovementStatus::missingData:
            return rgnTrajectoryMissingData;
        case MovementStatus::phaseLimit:
            return rgnTrajectoryPhaseLimit;
    }
    return rgnTrajectoryUnavailable;
}
uint32_t refusalCode(MovementRefusal refusal) noexcept {
    switch (refusal) {
        case MovementRefusal::none:
            return rgnMovementRefusalNone;
        case MovementRefusal::duration:
            return rgnMovementRefusalDuration;
        case MovementRefusal::range:
            return rgnMovementRefusalRange;
        case MovementRefusal::velocity:
            return rgnMovementRefusalVelocity;
        case MovementRefusal::acceleration:
            return rgnMovementRefusalAcceleration;
        case MovementRefusal::launch:
            return rgnMovementRefusalLaunch;
        case MovementRefusal::landing:
            return rgnMovementRefusalLanding;
        case MovementRefusal::support:
            return rgnMovementRefusalSupport;
        case MovementRefusal::collision:
            return rgnMovementRefusalCollision;
        case MovementRefusal::capability:
            return rgnMovementRefusalCapability;
        case MovementRefusal::coverage:
            return rgnMovementRefusalCoverage;
        case MovementRefusal::endpoint:
            return rgnMovementRefusalEndpoint;
    }
    return rgnMovementRefusalNone;
}
MovementStatus scopeFailure(const search_wire::SourceScope& scope) noexcept {
    using enum SearchSourceStatus;
    switch (scope.status(ready)) {
        case ready:
            return MovementStatus::ready;
        case workLimit:
            return MovementStatus::workLimit;
        case memoryLimit:
        case stateLimit:
            return MovementStatus::memoryLimit;
        case allocationFailure:
            return MovementStatus::allocationFailure;
        case numericRange:
            return MovementStatus::numericRange;
        case stale:
            return MovementStatus::stale;
        case missingData:
            return MovementStatus::missingData;
        case unsupported:
            return MovementStatus::unsupported;
        case invalid:
            return MovementStatus::invalidInput;
        case callbackFailure:
            return MovementStatus::callbackFailure;
    }
    return MovementStatus::callbackFailure;
}
struct QueryGuard {
    TrajectoryScope* scope;
    bool callbackActive;
    explicit QueryGuard(TrajectoryScope& value) noexcept
        : scope(std::exchange(activeTrajectory, nullptr)),
          callbackActive(std::exchange(value.callback().callbackActive, false)) {}
    ~QueryGuard() {
        scope->callback().callbackActive = callbackActive;
        activeTrajectory = scope;
    }
};
template <class Output, class Read>
RgnStatus query(uint64_t token,
                Output* output,
                uint32_t* detail,
                Read&& read,
                bool preserveDiagnostic = false) noexcept {
    if (detail)
        *detail = rgnTrajectoryUnavailable;
    if (!output || !detail)
        return rgnInvalid;
    *output = {};
    auto* scope = TrajectoryScope::find(token);
    if (!scope)
        return rgnStale;
    // Fixed-size borrow/guard: O(1) stack and retained state, no heap or registry.
    // Hide both trajectory and technical token while model/pose code runs.
    // Kernel/host query work and scratch are charged to the existing context.
    const QueryGuard guard(*scope);
    MovementStatus result{};
    try {
        result = read(*scope, *output);
    } catch (const QuotaResource::LimitExceeded&) {
        result = MovementStatus::memoryLimit;
        *output = {};
    } catch (const std::bad_alloc&) {
        result = MovementStatus::allocationFailure;
        *output = {};
    } catch (...) {
        result = MovementStatus::callbackFailure;
        *output = {};
    }
    scope->latch(result);
    const auto resolved = scope->outcome(result);
    if (resolved != result || (!preserveDiagnostic && resolved != MovementStatus::ready))
        *output = {};
    *detail = detailCode(resolved);
    return wire(resolved);
}
}
TrajectoryScope::TrajectoryScope(MovementTrajectory& value,
                                 const MovementCandidate& candidate,
                                 SourceRevision revision,
                                 WorkContext& context)
    : trajectory(value), source(revision), model(candidate.modelRevision()),
      body(candidate.request().body), callback_(context),
      previous_(std::exchange(activeTrajectory, this)) {}
TrajectoryScope::~TrajectoryScope() {
    activeTrajectory = previous_;
}
bool TrajectoryScope::busy() noexcept {
    return activeTrajectory != nullptr;
}
TrajectoryScope* TrajectoryScope::find(uint64_t token) noexcept {
    return activeTrajectory && activeTrajectory->token() == token
                   && search_wire::sourceScope(token) == &activeTrajectory->callback_
               ? activeTrajectory
               : nullptr;
}
void TrajectoryScope::latch(MovementStatus status) noexcept {
    // Expected geometric refusals/coverage limits remain diagnostics. Resource,
    // coherence or producer failures cannot be ignored to publish READY.
    if (failure_ != MovementStatus::ready)
        return;
    switch (status) {
        case MovementStatus::workLimit:
        case MovementStatus::memoryLimit:
        case MovementStatus::allocationFailure:
        case MovementStatus::callbackFailure:
        case MovementStatus::numericRange:
        case MovementStatus::stale:
        case MovementStatus::invalidInput:
        case MovementStatus::invalidSettings:
        case MovementStatus::missingData:
        case MovementStatus::phaseLimit:
            failure_ = status;
            break;
        default:
            break;
    }
}
MovementStatus TrajectoryScope::outcome(MovementStatus status) const noexcept {
    if (callback_.context.work.exhausted())
        return MovementStatus::workLimit;
    const auto failure = scopeFailure(callback_);
    if (failure != MovementStatus::ready)
        return failure;
    return failure_ == MovementStatus::ready ? status : failure_;
}
RgnStatus TrajectoryScope::outcome(RgnStatus status) const noexcept {
    const auto initial = movementCallbackStatus(status);
    const auto final = outcome(initial);
    return final == initial ? status : wire(final);
}
extern "C" RgnStatus rgnTrajectoryInspect(uint64_t token, RgnTrajectoryInfo* output) {
    uint32_t detail{};
    return query(token, output, &detail, [](auto& scope, auto& out) {
        const auto duration = scope.trajectory.duration();
        if (!std::isfinite(duration) || duration < 0)
            return MovementStatus::invalidInput;
        out = {{scope.source.identity, scope.source.revision},
               {scope.model.identity, scope.model.revision},
               scope.body.value,
               duration};
        return MovementStatus::ready;
    });
}
extern "C" RgnStatus
rgnTrajectorySample(uint64_t token, double time, RgnHostMovementSample* output, uint32_t* detail) {
    return query(token, output, detail, [&](auto& scope, auto& out) {
        const auto result = scope.trajectory.sample(time);
        if (result.status == MovementStatus::ready) {
            const auto& s = result.sample;
            if (!s.position.finite() || !s.velocity.finite() || !s.acceleration.finite())
                return MovementStatus::invalidInput;
            const MovementState state{
                s.position, s.velocity, s.contact ? s.contact->support : std::nullopt, s.hostState};
            out = {wire(state), wire(s.acceleration), s.contact ? 1U : 0U, 0};
        }
        return result.status;
    });
}
extern "C" RgnStatus
rgnTrajectoryBounds(uint64_t token, double begin, double end, RgnBounds* output, uint32_t* detail) {
    return query(token, output, detail, [&](auto& scope, auto& out) {
        const auto result = scope.trajectory.bounds(begin, end);
        if (result.status == MovementStatus::ready) {
            if (!result.bounds)
                return MovementStatus::invalidInput;
            out = {wire(result.bounds->minimum()), wire(result.bounds->maximum())};
        }
        return result.status;
    });
}
extern "C" RgnStatus rgnTrajectoryCheckBoundary(uint64_t token,
                                                const RgnAnchorBoundary* input,
                                                RgnMovementCheck* output) {
    const auto captured = input ? *input : RgnAnchorBoundary{};
    if (!output)
        return rgnInvalid;
    return query(
        token,
        output,
        &output->detail,
        [&](auto& scope, auto& out) {
            if (!input || captured.maximumSubdivision > std::numeric_limits<std::size_t>::max())
                return MovementStatus::invalidInput;
            const auto result =
                checkAnchorBoundary({vector(captured.center),
                                     captured.radius,
                                     static_cast<std::size_t>(captured.maximumSubdivision),
                                     revision(captured.source)},
                                    scope.source,
                                    scope.trajectory,
                                    scope.callback().context);
            out.source = {result.source.identity, result.source.revision};
            out.refusal = refusalCode(result.refusal);
            out.coverage = result.coverage == MovementCoverage::wholeMovement
                               ? rgnMovementWhole
                               : rgnMovementEndpoints;
            out.hasCheck = 1;
            return result.status;
        },
        true);
}
extern "C" RgnStatus
rgnSteeringTrajectorySample(uint64_t token, double time, RgnReferenceSample* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    RgnHostMovementSample sample{};
    uint32_t detail{};
    const auto status = rgnTrajectorySample(token, time, &sample, &detail);
    if (status == rgnReady)
        *output = {sample.state.position,
                   sample.state.velocity,
                   sample.acceleration,
                   sample.state.hostState};
    return status;
}
extern "C" RgnStatus
rgnSteeringTrajectoryBounds(uint64_t token, double begin, double end, RgnBounds* output) {
    uint32_t detail{};
    return rgnTrajectoryBounds(token, begin, end, output, &detail);
}

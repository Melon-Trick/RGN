// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "wire.h"
#include "../plan.h"

using namespace rgn;
namespace rgn_java::movement_wire {
RgnHostMovementCandidate candidate(const MovementCandidate& value) noexcept {
    const auto source = value.sourceRevision();
    return {wire(value),
            {source.identity, source.revision},
            value.request().body.value,
            value.program().priority,
            0};
}
RgnHostMovementSample sample(const MovementSample& value) noexcept {
    const MovementState state{value.position,
                              value.velocity,
                              value.contact ? value.contact->support : std::nullopt,
                              value.hostState};
    return {wire(state), wire(value.acceleration), value.contact ? 1U : 0U, 0};
}
uint32_t detail(MovementStatus status) noexcept {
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
uint32_t refusal(MovementRefusal refusal) noexcept {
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
uint32_t coverage(MovementCoverage value) noexcept {
    return value == MovementCoverage::wholeMovement ? rgnMovementWhole : rgnMovementEndpoints;
}
std::optional<MovementStatus> readDetail(uint32_t value) noexcept {
    switch (value) {
        case rgnTrajectoryReady:
            return MovementStatus::ready;
        case rgnTrajectoryRefused:
            return MovementStatus::refused;
        case rgnTrajectoryUnsupported:
            return MovementStatus::unsupported;
        case rgnTrajectoryInvalidInput:
            return MovementStatus::invalidInput;
        case rgnTrajectoryInvalidSettings:
            return MovementStatus::invalidSettings;
        case rgnTrajectoryStale:
            return MovementStatus::stale;
        case rgnTrajectoryWorkLimit:
            return MovementStatus::workLimit;
        case rgnTrajectoryMemoryLimit:
            return MovementStatus::memoryLimit;
        case rgnTrajectoryAllocationFailure:
            return MovementStatus::allocationFailure;
        case rgnTrajectoryCallbackFailure:
            return MovementStatus::callbackFailure;
        case rgnTrajectoryNumericRange:
            return MovementStatus::numericRange;
        case rgnTrajectoryMissingData:
            return MovementStatus::missingData;
        case rgnTrajectoryPhaseLimit:
            return MovementStatus::phaseLimit;
        default:
            return std::nullopt;
    }
}

std::optional<MovementRefusal> readRefusal(uint32_t value) noexcept {
    switch (value) {
        case rgnMovementRefusalNone:
            return MovementRefusal::none;
        case rgnMovementRefusalDuration:
            return MovementRefusal::duration;
        case rgnMovementRefusalRange:
            return MovementRefusal::range;
        case rgnMovementRefusalVelocity:
            return MovementRefusal::velocity;
        case rgnMovementRefusalAcceleration:
            return MovementRefusal::acceleration;
        case rgnMovementRefusalLaunch:
            return MovementRefusal::launch;
        case rgnMovementRefusalLanding:
            return MovementRefusal::landing;
        case rgnMovementRefusalSupport:
            return MovementRefusal::support;
        case rgnMovementRefusalCollision:
            return MovementRefusal::collision;
        case rgnMovementRefusalCapability:
            return MovementRefusal::capability;
        case rgnMovementRefusalCoverage:
            return MovementRefusal::coverage;
        case rgnMovementRefusalEndpoint:
            return MovementRefusal::endpoint;
        default:
            return std::nullopt;
    }
}

}

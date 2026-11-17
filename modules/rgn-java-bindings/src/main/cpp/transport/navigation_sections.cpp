// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation_profile.h"
#include <algorithm>
#include <bit>

using namespace rgn;
using namespace rgn_java;

namespace {
RgnStatus optionalKey(RgnSteeringKey input, std::size_t maximum, std::string_view& output) {
    if (!input.data && !input.bytes) {
        output = {};
        return rgnReady;
    }
    return profileKey(input, maximum, output);
}
RgnStatus avoidance(const RgnNavigationAvoidance& input,
                    SourceRevision frame,
                    AvoidancePhaseSettings& output) {
    if (input.settings.reserved)
        return rgnInvalid;
    if (frame.identity && revision(input.frame) != frame)
        return rgnStale;
    output = {revision(input.frame),
              input.settings.trackingError,
              input.settings.maximumNeighbors,
              input.settings.maximumSubdivision};
    return rgnReady;
}
RgnStatus following(const RgnNavigationFollowing& input,
                    const RgnNavigationResolutionLimits& limits,
                    SourceRevision frame,
                    NavigationFollowingSettings& output,
                    WorkBudget& work) {
    if ((input.weights != nullptr) != (input.weightCount != 0))
        return rgnInvalid;
    if (input.weightCount > limits.followingCandidates
        || input.weightCount > input.maximumCandidates
        || input.weightCount > PTRDIFF_MAX / sizeof(double))
        return rgnMemoryLimit;
    const auto maximumKey = std::min(input.maximumKeyBytes, limits.maximumStrategyKeyBytes);
    std::string_view linear;
    if (auto status = optionalKey(input.strategy, maximumKey, linear); status != rgnReady)
        return status;
    if (!work.consume(linear.size()))
        return rgnWorkLimit;
    // K linear-key bytes are copied, W weights and axis keys stay borrowed.
    // O(K) conversion time/temporary string bytes; native validation/copy under
    // the result's following quota charges W and all keys separately.
    output = {{std::string(linear),
               input.lookAheadDistance,
               input.maximumPhaseCost,
               input.maximumLookAheadPhases,
               input.maximumModels,
               input.maximumFixedJunctions,
               input.maximumCandidates,
               input.maximumKeyBytes,
               input.scratchBytes,
               {},
               input.maximumRecoveryPhases},
              input.weightCount ? std::span{input.weights, input.weightCount}
                                : std::span<const double>{},
              input.policyBytes};
    if (input.axes) {
        if (!frame.identity)
            return rgnUnsupported;
        const auto& axes = *input.axes;
        if (axes.reserved || axes.facingTarget > rgnFollowingFaceIndependent)
            return rgnInvalid;
        std::string_view radial, tangential, facing;
        if (const auto status = optionalKey(axes.radial, maximumKey, radial); status != rgnReady)
            return status;
        if (const auto status = optionalKey(axes.tangential, maximumKey, tangential);
            status != rgnReady)
            return status;
        if (const auto status = profileKey(axes.facing, maximumKey, facing); status != rgnReady)
            return status;
        output.oriented = PathSteeringAxes{radial,
                                           tangential,
                                           facing,
                                           optionalProfileVector(axes.tangentNormal),
                                           optionalProfileVector(axes.facingNormal),
                                           optionalProfileVector(axes.reversalAxis),
                                           axes.facingTarget == rgnFollowingFaceIndependent
                                               ? PathFacingTarget::independent
                                               : PathFacingTarget::translation};
    }
    if (input.avoidance) {
        AvoidancePhaseSettings settings{};
        if (const auto status = avoidance(*input.avoidance, frame, settings); status != rgnReady)
            return status;
        output.selection.avoidance = settings;
    }
    return rgnReady;
}
} // namespace

std::optional<Vec3> rgn_java::optionalProfileVector(const RgnVec3* input) noexcept {
    return input ? std::optional{vector(*input)} : std::nullopt;
}

SteeringSettings rgn_java::steeringSettings(const RgnNavigationSteering& input) noexcept {
    const auto scalar = [](const double* value) -> std::optional<double> {
        return value ? std::optional{*value} : std::nullopt;
    };
    SteeringSettings result{input.maximumSpeed,
                            input.maximumAcceleration,
                            input.arrivalRadius,
                            input.slowingRadius,
                            input.maximumTerms,
                            input.scratchBytes,
                            {},
                            {},
                            {}};
    if (input.fleeDistance)
        result.flee = FleeSettings{*input.fleeDistance};
    if (const auto* value = input.prediction)
        result.prediction =
            SteeringPredictionSettings{value->maximumTime, scalar(value->maximumAcceleration)};
    if (const auto* value = input.range)
        result.range = SteeringRangeSettings{value->minimumDistance,
                                             value->preferredDistance,
                                             value->maximumDistance,
                                             value->responseTime};
    if (input.tangentialSpeed)
        result.tangential = SteeringTangentialSettings{*input.tangentialSpeed};
    if (const auto* value = input.facing)
        result.facing = SteeringFacingSettings{
            value->responseTime, value->maximumSpeed, value->maximumAcceleration};
    if (input.planeResponseTime)
        result.plane = SteeringPlaneSettings{*input.planeResponseTime};
    result.rendezvousResponseTime = scalar(input.rendezvousResponseTime);
    if (const auto* value = input.spring)
        result.spring = SteeringSpringSettings{value->stiffness,
                                               value->damping,
                                               value->maximumInterval,
                                               scalar(value->preferredDistance)};
    return result;
}

NavigationOverridePolicy rgn_java::profileRequestPolicy(uint32_t sections) noexcept {
    return {.strategy = (sections & rgnProfileRequestStrategy) != 0,
            .search = (sections & rgnProfileRequestSearch) != 0,
            .checks = (sections & rgnProfileRequestChecks) != 0,
            .sequence = (sections & rgnProfileRequestSequence) != 0,
            .execution = (sections & rgnProfileRequestExecution) != 0,
            .path = (sections & rgnProfileRequestPath) != 0,
            .incremental = (sections & rgnProfileRequestIncremental) != 0,
            .steering = (sections & rgnProfileRequestSteering) != 0,
            .smoothing = (sections & rgnProfileRequestSmoothing) != 0,
            .following = (sections & rgnProfileRequestFollowing) != 0,
            .steeringAvoidance = (sections & rgnProfileRequestSteeringAvoidance) != 0};
}

uint32_t rgn_java::requestedSections(const RgnNavigationSections& input,
                                     const RgnSearchKey* strategy) noexcept {
    return (input.strategy || strategy ? rgnProfileRequestStrategy : 0)
           | (input.checks ? rgnProfileRequestChecks : 0)
           | (input.sequence ? rgnProfileRequestSequence : 0)
           | (input.execution ? rgnProfileRequestExecution : 0)
           | (input.incremental ? rgnProfileRequestIncremental : 0)
           | (input.steering ? rgnProfileRequestSteering : 0)
           | (input.smoothing ? rgnProfileRequestSmoothing : 0)
           | (input.following ? rgnProfileRequestFollowing : 0)
           | (input.steeringAvoidance ? rgnProfileRequestSteeringAvoidance : 0);
}

RgnStatus rgn_java::readNavigationSections(const RgnNavigationSections& input,
                                           const RgnNavigationResolutionLimits& limits,
                                           SourceRevision frame,
                                           NavigationOverrides& output,
                                           WorkBudget& work,
                                           const RgnSearchKey* strategy) {
    // Nine optional descriptors: O(1) fixed conversion, plus the charged
    // following key/smoothing chain costs. Inputs borrow scalars and spans only
    // until resolution; the kernel owns published settings and immutable tables.
    if (strategy && (input.strategy || input.incremental))
        return rgnInvalid;
    if (!work.consume(std::popcount(requestedSections(input, strategy))))
        return rgnWorkLimit;
    if (strategy) {
        std::string_view key;
        if (const auto status =
                profileKey({strategy->data, strategy->bytes}, limits.maximumStrategyKeyBytes, key);
            status != rgnReady)
            return status;
        // K key bytes: bounded O(K) conversion/copy. The native resolver still
        // checks permissions/provenance; value allocators/control are separate.
        if (!work.consume(key.size()))
            return rgnWorkLimit;
        output.strategy = std::string(key);
    } else if (input.strategy) {
        const auto key = strategyKey(*input.strategy);
        if (key.empty())
            return rgnUnsupported;
        output.strategy = std::string(key);
    }
    if (input.checks) {
        const auto& value = *input.checks;
        output.checks = MovementChecks{value.bytes, value.positionError, value.velocityError};
    }
    if (input.sequence) {
        const auto& value = *input.sequence;
        output.sequence = MovementSequenceLimits{value.phases, value.scratchBytes, value.bytes};
    }
    if (input.execution) {
        const auto& value = *input.execution;
        if (value.reserved || value.hasRecovery > 1)
            return rgnInvalid;

        output.execution = MovementExecutionSettings{value.positionError,
                                                     value.velocityError,
                                                     value.timeError,
                                                     value.maximumStep,
                                                     value.samplingBytes};
        if (value.hasRecovery) {
            const auto& policy = value.recovery;
            if (policy.hasRejoin > 1 || policy.rejoinDuringPhase > 1
                || policy.afterDeviation > rgnRecoveryWaitForObservation
                || policy.afterStaleInput > rgnRecoveryWaitForObservation)
                return rgnInvalid;
            const auto continuation = [](uint32_t action) {
                switch (action) {
                    case rgnRecoveryReplan:
                        return RecoveryContinuation::replan;
                    case rgnRecoveryWaitForObservation:
                        return RecoveryContinuation::waitForObservation;
                    default:
                        return RecoveryContinuation::stop;
                }
            };
            output.execution->recovery = NavigationRecoverySettings{
                policy.hasRejoin ? std::optional{RecoveryDeviationLimits{
                                       policy.maximumPositionError, policy.maximumVelocityError}}
                                 : std::nullopt,
                continuation(policy.afterDeviation),
                continuation(policy.afterStaleInput),
                policy.rejoinDuringPhase != 0};
        }
    }
    if (input.incremental
        && (input.incremental->reserved
            || incrementalStrategyKey(input.incremental->strategy).empty()))
        return rgnInvalid;
    if (input.steering)
        output.steering = steeringSettings(*input.steering);
    if (input.smoothing) {
        if (const auto status = configureSmoothing(output.smoothing, *input.smoothing, work);
            status != rgnReady)
            return status;
    }
    if (input.following) {
        NavigationFollowingSettings values{};
        if (const auto status = following(*input.following, limits, frame, values, work);
            status != rgnReady)
            return status;
        output.following = std::move(values);
    }
    if (input.steeringAvoidance) {
        AvoidancePhaseSettings values{};
        if (const auto status = avoidance(*input.steeringAvoidance, frame, values);
            status != rgnReady)
            return status;
        output.steeringAvoidance = values;
    }
    return rgnReady;
}

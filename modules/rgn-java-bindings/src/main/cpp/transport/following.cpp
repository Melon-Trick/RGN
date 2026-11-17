// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"
#include "steering_wire.h"

namespace {
using namespace rgn;
using namespace rgn_java;

bool validRevision(RgnRevision value) noexcept {
    return value.identity && value.revision;
}
} // namespace

RgnStatus rgn_java::configurationStatus(ConfigurationStatus status) noexcept {
    switch (status) {
        case ConfigurationStatus::ready:
            return rgnReady;
        case ConfigurationStatus::forbiddenOverride:
            return rgnRefused;
        case ConfigurationStatus::workLimit:
            return rgnWorkLimit;
        case ConfigurationStatus::memoryLimit:
        case ConfigurationStatus::collectionLimit:
        case ConfigurationStatus::keyLimit:
            return rgnMemoryLimit;
        case ConfigurationStatus::allocationFailure:
            return rgnAllocationFailure;
        case ConfigurationStatus::callbackFailure:
            return rgnCallbackFailure;
        default:
            return rgnInvalid;
    }
}

RgnStatus rgn_java::configureProfileOptions(NavigationSettings& values,
                                            const RgnNavigationOptions* options,
                                            const RgnOrientedFollowingAxes* orientation,
                                            const RgnFollowingAvoidanceSettings* avoidance,
                                            RgnRevision frame,
                                            WorkBudget& work,
                                            uint32_t replacedSections) {
    const bool readFollowing = !(replacedSections & rgnProfileRequestFollowing);
    const bool readSteering = !(replacedSections & rgnProfileRequestSteering);
    if ((orientation
         && (!validRevision(frame)
             || ((readFollowing || readSteering) && (!options || !options->following))))
        || (readFollowing && avoidance && !orientation))
        return rgnInvalid;
    if (!options)
        return rgnReady;
    if (options->smoothing && !(replacedSections & rgnProfileRequestSmoothing)) {
        const auto status = configureSmoothing(values, *options->smoothing, work);
        if (status != rgnReady)
            return status;
    }
    const auto* following = options->following;
    if (!following || (!readFollowing && !readSteering))
        return rgnReady;
    const auto& input = *following;
    const auto wellFormed = [](RgnSteeringKey key) {
        return (key.data != nullptr) == (key.bytes != 0);
    };
    if (readFollowing) {
        if (!wellFormed(input.strategy) || (input.weights != nullptr) != (input.weightCount != 0)
            || (!orientation && (!input.strategy.bytes || !input.weightCount)))
            return rgnInvalid;

        // Only the linear key is copied here. Axis keys and weights are borrowed
        // until the resolver owns them under maximumConfigurationBytes. For K
        // linear key bytes this conversion uses O(K) work and temporary storage.
        if (input.strategy.bytes > input.maximumKeyBytes || input.strategy.bytes > PTRDIFF_MAX
            || input.weightCount > input.maximumCandidates
            || input.weightCount > static_cast<uint64_t>(PTRDIFF_MAX) / sizeof(double))
            return rgnMemoryLimit;
        if (!work.consume(input.strategy.bytes))
            return rgnWorkLimit;
    }
    RgnSteeringInput steering{};
    steering.maximumSpeed = input.maximumSpeed;
    steering.maximumAcceleration = input.maximumAcceleration;
    steering.arrivalRadius = input.arrivalRadius;
    steering.slowingRadius = input.slowingRadius;
    steering.maximumTerms = input.maximumSteeringTerms;
    steering.maximumScratchBytes = input.maximumSteeringScratchBytes;
    steering.fleeDistance = input.fleeDistance;
    if (orientation) {
        const auto& axes = *orientation;
        if (readFollowing
            && (axes.reserved || axes.facingTarget > rgnFollowingFaceIndependent
                || !axes.facing.bytes || !wellFormed(axes.facing) || !wellFormed(axes.radial)
                || !wellFormed(axes.tangential)))
            return rgnInvalid;
        if (readFollowing)
            for (const auto key : {axes.radial, axes.tangential, axes.facing}) {
                if (key.bytes > input.maximumKeyBytes || key.bytes > PTRDIFF_MAX)
                    return rgnMemoryLimit;
            }
        steering.prediction = axes.prediction;
        steering.range = axes.range;
        steering.tangentialSpeed = axes.tangentialSpeed;
        steering.facing = &axes.angular;
    }
    if (readSteering)
        values.steering = steering_wire::settings(steering);
    if (readFollowing) {
        values.following = NavigationFollowingSettings{
            {input.strategy.bytes ? std::string(input.strategy.data, input.strategy.bytes)
                                  : std::string{},
             input.lookAheadDistance,
             input.maximumPhaseCost,
             input.maximumLookAheadPhases,
             input.maximumModels,
             input.maximumFixedJunctions,
             input.maximumCandidates,
             input.maximumKeyBytes,
             input.maximumScratchBytes,
             {},
             input.maximumRecoveryPhases},
            input.weightCount ? std::span{input.weights, input.weightCount}
                              : std::span<const double>{},
            input.maximumPolicyBytes};
        if (orientation) {
            const auto& axes = *orientation;
            const auto view = [](RgnSteeringKey key) {
                return key.bytes ? std::string_view(key.data, key.bytes) : std::string_view{};
            };
            values.following->oriented = PathSteeringAxes{
                view(axes.radial),
                view(axes.tangential),
                view(axes.facing),
                steering_wire::optionalVector(axes.tangentNormal),
                steering_wire::optionalVector(axes.facingNormal),
                steering_wire::optionalVector(axes.reversalAxis),
                axes.facingTarget == rgnFollowingFaceIndependent ? PathFacingTarget::independent
                                                                 : PathFacingTarget::translation};
        }
        if (avoidance) {
            if (avoidance->reserved || !input.strategy.bytes)
                return rgnInvalid;
            values.following->selection.avoidance =
                AvoidancePhaseSettings{revision(frame),
                                       avoidance->trackingError,
                                       avoidance->maximumNeighbors,
                                       avoidance->maximumSubdivision};
        }
    }
    return (!readSteering || validSteeringSettings(*values.steering))
                   && (!readFollowing || orientation
                       || validPathFollowingSettings(values.following->selection))
               ? rgnReady
               : rgnInvalid;
}

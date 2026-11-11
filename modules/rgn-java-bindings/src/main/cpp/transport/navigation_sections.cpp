// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation_profile.h"
#include "steering_program.h"
#include "steering_wire.h"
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
                                           steering_wire::optionalVector(axes.tangentNormal),
                                           steering_wire::optionalVector(axes.facingNormal),
                                           steering_wire::optionalVector(axes.reversalAxis),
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
SteeringSettings steering(const RgnNavigationSteering& input) {
    RgnSteeringInput values{};
    values.maximumSpeed = input.maximumSpeed;
    values.maximumAcceleration = input.maximumAcceleration;
    values.arrivalRadius = input.arrivalRadius;
    values.slowingRadius = input.slowingRadius;
    values.maximumTerms = input.maximumTerms;
    values.maximumScratchBytes = input.scratchBytes;
    values.fleeDistance = input.fleeDistance;
    values.prediction = input.prediction;
    values.range = input.range;
    values.tangentialSpeed = input.tangentialSpeed;
    values.facing = input.facing;
    RgnSteeringExtendedComposition extra{};
    extra.planeResponseTime = input.planeResponseTime;
    extra.rendezvousResponseTime = input.rendezvousResponseTime;
    return steering_wire::settings(values, &extra, input.spring);
}
} // namespace

RgnNavigationSectionOrigins
rgn_java::navigationSectionOrigins(const NavigationConfiguration& config) noexcept {
    const auto& origin = config.origins();
    RgnNavigationSectionOrigins result{};
    const auto add = [&](uint32_t section, std::optional<ConfigurationOrigin> value) {
        if (!value)
            return;
        result.present |= section;
        if (*value == ConfigurationOrigin::request)
            result.request |= section;
        if (*value == ConfigurationOrigin::profile)
            result.profile |= section;
    };
    add(rgnProfileRequestStrategy, origin.strategy);
    add(rgnProfileRequestSearch, origin.search);
    add(rgnProfileRequestChecks, origin.checks);
    add(rgnProfileRequestSequence, origin.sequence);
    add(rgnProfileRequestExecution, origin.execution);
    add(rgnProfileRequestPath, origin.path);
    add(rgnProfileRequestIncremental, origin.incremental);
    add(rgnProfileRequestSteering, origin.steering);
    add(rgnProfileRequestSmoothing, origin.smoothing);
    add(rgnProfileRequestFollowing, origin.following);
    add(rgnProfileRequestSteeringAvoidance, origin.steeringAvoidance);
    add(rgnProfileRequestSteeringRecipe, origin.steeringChoice);
    return result;
}

uint32_t rgn_java::requestedSections(const RgnNavigationSections& input,
                                     const RgnSteeringChoice* choice,
                                     const RgnSearchKey* strategy) noexcept {
    return (input.strategy || strategy ? rgnProfileRequestStrategy : 0)
           | (input.checks ? rgnProfileRequestChecks : 0)
           | (input.sequence ? rgnProfileRequestSequence : 0)
           | (input.execution ? rgnProfileRequestExecution : 0)
           | (input.incremental ? rgnProfileRequestIncremental : 0)
           | (input.steering ? rgnProfileRequestSteering : 0)
           | (input.smoothing ? rgnProfileRequestSmoothing : 0)
           | (input.following ? rgnProfileRequestFollowing : 0)
           | (input.steeringAvoidance ? rgnProfileRequestSteeringAvoidance : 0)
           | (input.steeringRecipe || choice ? rgnProfileRequestSteeringRecipe : 0);
}

RgnStatus rgn_java::readNavigationSections(const RgnNavigationSections& input,
                                           const RgnNavigationResolutionLimits& limits,
                                           SourceRevision frame,
                                           NavigationOverrides& output,
                                           WorkBudget& work,
                                           const RgnSteeringChoice* choice,
                                           bool useFollowingProgram,
                                           const RgnSearchKey* strategy) {
    // Ten optional descriptors: O(1) fixed conversion, plus the charged
    // following key/smoothing chain costs. Inputs borrow scalars and spans only
    // until resolution; the kernel owns published settings and immutable tables.
    if ((strategy && (input.strategy || input.incremental)) || (choice && input.steeringRecipe)
        || (useFollowingProgram
            && (!input.following || input.following->strategy.data
                || input.following->strategy.bytes)))
        return rgnInvalid;
    if (!work.consume(std::popcount(requestedSections(input, choice, strategy))))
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
        output.steering = steering(*input.steering);
    if (input.steeringRecipe) {
        const auto status = steering_wire::copyRecipe(input.steeringRecipe, output.steeringChoice);
        if (status != rgnReady)
            return status;
    }
    if (choice) {
        if (const auto status = steering_wire::copyChoice(*choice, output.steeringChoice);
            status != rgnReady)
            return status;
    }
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
        values.useSteeringProgram = useFollowingProgram;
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

namespace {
RgnSteeringKey borrowedKey(std::string_view key) noexcept {
    return {key.empty() ? nullptr : key.data(), key.size()};
}
RgnNavigationAvoidance avoidanceInfo(const AvoidancePhaseSettings& value) noexcept {
    return {{value.frame.identity, value.frame.revision},
            {value.trackingError, value.maximumNeighbors, value.maximumSubdivision, 0}};
}
RgnNavigationSteeringInfo steeringInfo(const SteeringSettings& value) noexcept {
    RgnNavigationSteeringInfo result{};
    result.maximumSpeed = value.maximumSpeed;
    result.maximumAcceleration = value.maximumAcceleration;
    result.arrivalRadius = value.arrivalRadius;
    result.slowingRadius = value.slowingRadius;
    result.maximumTerms = value.maximumTerms;
    result.scratchBytes = value.maximumScratchBytes;
    if (value.flee) {
        result.present |= rgnNavigationSteeringFlee;
        result.fleeDistance = value.flee->safeDistance;
    }
    if (value.prediction) {
        result.present |= rgnNavigationSteeringPrediction;
        result.maximumPredictionTime = value.prediction->maximumPredictionTime;
        if (value.prediction->maximumTargetAcceleration) {
            result.present |= rgnNavigationSteeringTargetAcceleration;
            result.maximumTargetAcceleration = *value.prediction->maximumTargetAcceleration;
        }
    }
    if (value.range) {
        result.present |= rgnNavigationSteeringRange;
        const auto& r = *value.range;
        result.range = {r.minimumDistance, r.preferredDistance, r.maximumDistance, r.responseTime};
    }
    if (value.tangential) {
        result.present |= rgnNavigationSteeringTangential;
        result.tangentialSpeed = value.tangential->speed;
    }
    if (value.facing) {
        result.present |= rgnNavigationSteeringFacing;
        const auto& f = *value.facing;
        result.facing = {f.responseTime, f.maximumAngularSpeed, f.maximumAngularAcceleration};
    }
    if (value.plane) {
        result.present |= rgnNavigationSteeringPlane;
        result.planeResponseTime = value.plane->responseTime;
    }
    if (value.rendezvousResponseTime) {
        result.present |= rgnNavigationSteeringRendezvous;
        result.rendezvousResponseTime = *value.rendezvousResponseTime;
    }
    if (value.spring) {
        result.present |= rgnNavigationSteeringSpring;
        const auto& spring = *value.spring;
        result.springStiffness = spring.stiffness;
        result.springDamping = spring.damping;
        result.springMaximumInterval = spring.maximumInterval;
        if (spring.preferredDistance) {
            result.present |= rgnNavigationSteeringSpringDistance;
            result.springPreferredDistance = *spring.preferredDistance;
        }
    }
    return result;
}
RgnNavigationSmoothingInfo smoothingInfo(const SmoothingSettings& value) noexcept {
    RgnNavigationSmoothingInfo result{};
    result.strategyCount = value.strategies().size();
    result.maximumPasses = value.maximumPasses;
    result.maximumAttempts = value.maximumAttempts;
    result.maximumSpan = value.maximumSpan;
    result.maximumModels = value.maximumModels;
    result.maximumFixedJunctions = value.maximumFixedJunctions;
    result.scratchBytes = value.maximumScratchBytes;
    result.outputBytes = value.maximumOutputBytes;
    if (value.gradient) {
        result.hasGradient = 1;
        result.maximumGradientIterations = value.gradient->maximumIterations;
        result.gradientFidelity = value.gradient->fidelityWeight;
        result.gradientStep = value.gradient->step;
        result.maximumDisplacement = value.gradient->maximumDisplacement;
        result.convergenceDistance = value.gradient->convergenceDistance;
    }
    if (value.natural) {
        result.hasNatural = 1;
        result.naturalMaximumDisplacement = value.natural->maximumDisplacement;
        result.maximumAccelerationError = value.natural->maximumAccelerationError;
    }
    return result;
}
RgnNavigationFollowingInfo followingInfo(const NavigationFollowingSettings& value) noexcept {
    RgnNavigationFollowingInfo result{};
    const auto& s = value.selection;
    result.strategy = borrowedKey(s.strategy);
    result.weights = value.weights.empty() ? nullptr : value.weights.data();
    result.weightCount = value.weights.size();
    result.lookAheadDistance = s.lookAheadDistance;
    result.maximumPhaseCost = s.maximumPhaseCost;
    result.maximumLookAheadPhases = s.maximumLookAheadPhases;
    result.maximumModels = s.maximumModels;
    result.maximumFixedJunctions = s.maximumFixedJunctions;
    result.maximumCandidates = s.maximumCandidates;
    result.maximumKeyBytes = s.maximumKeyBytes;
    result.scratchBytes = s.maximumScratchBytes;
    result.policyBytes = value.maximumPolicyBytes;
    result.maximumRecoveryPhases = s.maximumRecoveryPhases;
    if (value.oriented) {
        result.axesPresent = rgnNavigationFollowingAxes;
        const auto& axes = *value.oriented;
        result.radial = borrowedKey(axes.radial);
        result.tangential = borrowedKey(axes.tangential);
        result.facing = borrowedKey(axes.facing);
        result.facingTarget = axes.facingTarget == PathFacingTarget::independent
                                  ? rgnFollowingFaceIndependent
                                  : rgnFollowingFaceTranslation;
        if (axes.tangentNormal) {
            result.axesPresent |= rgnNavigationFollowingTangentNormal;
            result.tangentNormal = wire(*axes.tangentNormal);
        }
        if (axes.facingNormal) {
            result.axesPresent |= rgnNavigationFollowingFacingNormal;
            result.facingNormal = wire(*axes.facingNormal);
        }
        if (axes.reversalAxis) {
            result.axesPresent |= rgnNavigationFollowingReversalAxis;
            result.reversalAxis = wire(*axes.reversalAxis);
        }
    }
    if (s.avoidance) {
        result.hasAvoidance = 1;
        result.avoidance = avoidanceInfo(*s.avoidance);
    }
    return result;
}
const NavigationConfiguration* inspected(const RgnNavigationProfile& profile,
                                         bool repair) noexcept {
    return repair ? (profile.value.repair ? &*profile.value.repair : nullptr)
                  : &profile.value.configuration;
}
} // namespace

namespace {
void writeSections(const NavigationConfiguration& config,
                   RgnNavigationSectionInfo& output) noexcept {
    const auto& values = config.values();
    output.origins = navigationSectionOrigins(config);
    output.strategy = borrowedKey(values.strategy);
    output.checks = {values.checks.maximumBytes,
                     values.checks.positionTolerance,
                     values.checks.velocityTolerance};
    output.sequence = {values.sequence.maximumPhases,
                       values.sequence.maximumScratchBytes,
                       values.sequence.maximumRetainedBytes};
    output.execution = {values.execution.positionTolerance,
                        values.execution.velocityTolerance,
                        values.execution.timeTolerance,
                        values.execution.maximumStep,
                        values.execution.maximumSamplingBytes};
    if (values.execution.recovery) {
        const auto& policy = *values.execution.recovery;
        const auto continuation = [](RecoveryContinuation action) -> uint32_t {
            switch (action) {
                case RecoveryContinuation::replan:
                    return rgnRecoveryReplan;
                case RecoveryContinuation::waitForObservation:
                    return rgnRecoveryWaitForObservation;
                default:
                    return rgnRecoveryStop;
            }
        };
        output.execution.hasRecovery = 1;
        output.execution.recovery = {policy.rejoin ? 1U : 0U,
                                     continuation(policy.afterDeviation),
                                     continuation(policy.afterStaleInput),
                                     policy.rejoinDuringPhase ? 1U : 0U,
                                     policy.rejoin ? policy.rejoin->maximumPositionError : 0,
                                     policy.rejoin ? policy.rejoin->maximumVelocityError : 0};
    }

    if (values.incremental) {
        output.incrementalScratchBytes = values.incremental->maximumScratchBytes;
        output.incrementalChangedStates = values.incremental->maximumChangedStates;
    }
    if (values.steering)
        output.steering = steeringInfo(*values.steering);
    if (values.smoothing)
        output.smoothing = smoothingInfo(*values.smoothing);
    if (values.following)
        output.following = followingInfo(*values.following);
    if (values.steeringAvoidance)
        output.steeringAvoidance = avoidanceInfo(*values.steeringAvoidance);
    if (values.steeringChoice) {
        const auto* recipe = steering_wire::fixedRecipe(values.steeringChoice);
        if (recipe)
            output.steeringRecipe = steering_wire::recipeInfo(*recipe);
    }
}
RgnStatus inspectSections(const RgnNavigationProfile* profile,
                          uint32_t repair,
                          RgnNavigationSectionInfo* output,
                          RgnSteeringRecipe** recipe,
                          RgnSteeringProgram** program,
                          bool withChoice) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (output)
        *output = {};
    if (recipe)
        *recipe = nullptr;
    if (program)
        *program = nullptr;
    if (!output || (withChoice && (!recipe || !program)))
        return rgnInvalid;
    if (const auto status = access(profile); status != rgnReady)
        return status;
    if (repair > 1)
        return rgnInvalid;
    const auto* config = inspected(*profile, repair);
    if (!config)
        return rgnAbsent;
    const auto& choice = config->values().steeringChoice;
    const auto* fixed = steering_wire::fixedRecipe(choice);
    if (choice && !fixed && !withChoice)
        return rgnUnsupported;
    const CallGuard call;
    try {
        RgnNavigationSectionInfo snapshot{};
        writeSections(*config, snapshot);
        RgnSteeringRecipe* sharedRecipe{};
        RgnSteeringProgram* sharedProgram{};
        // O(1) scalar/view snapshot and one fixed shared owner, no scan/copy of
        // guard nodes or recipe keys. Allocator/refcount/last retirement excluded.
        // Publish only after every fallible acquisition has succeeded.
        if (withChoice && choice) {
            if (fixed)
                sharedRecipe = steering_wire::shareRecipe(*fixed);
            else
                sharedProgram = steering_wire::shareProgram(std::get<SteeringProgram>(*choice));
        }
        *output = snapshot;
        if (withChoice) {
            *recipe = sharedRecipe;
            *program = sharedProgram;
        }
        return rgnReady;
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}
} // namespace

RgnStatus rgnNavigationProfileInspectSections(const RgnNavigationProfile* profile,
                                              uint32_t repair,
                                              RgnNavigationSectionInfo* output) {
    return inspectSections(profile, repair, output, nullptr, nullptr, false);
}
RgnStatus rgnNavigationProfileInspectSectionsWithChoice(const RgnNavigationProfile* profile,
                                                        uint32_t repair,
                                                        RgnNavigationSectionInfo* output,
                                                        RgnSteeringRecipe** recipe,
                                                        RgnSteeringProgram** program) {
    return inspectSections(profile, repair, output, recipe, program, true);
}
RgnStatus rgnNavigationProfileFollowingProgram(const RgnNavigationProfile* profile,
                                               uint32_t repair,
                                               uint32_t* enabled) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!enabled)
        return rgnInvalid;
    *enabled = 0;
    if (const auto status = access(profile); status != rgnReady)
        return status;
    if (repair > 1)
        return rgnInvalid;
    const auto* config = inspected(*profile, repair);
    if (!config)
        return rgnAbsent;
    if (const auto& following = config->values().following)
        *enabled = following->useSteeringProgram;
    return rgnReady;
}
RgnStatus rgnNavigationProfileSmoothingKey(const RgnNavigationProfile* profile,
                                           uint32_t repair,
                                           uint64_t index,
                                           RgnSteeringKey* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = access(profile); status != rgnReady)
        return status;
    if (repair > 1)
        return rgnInvalid;
    const auto* config = inspected(*profile, repair);
    if (!config)
        return rgnAbsent;
    const auto& smoothing = config->values().smoothing;
    if (!smoothing || index >= smoothing->strategies().size())
        return rgnAbsent;
    *output = borrowedKey(smoothing->strategies()[index]);
    return rgnReady;
}

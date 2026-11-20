// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "../../geometry/values.h"
#include "../../movement/values.h"
#include "../../movement/catalogue/values.h"
#include <limits>

namespace rgn_java::jni::profile {
namespace {
std::size_t sectionWork(const rgn::NavigationSettings& values) noexcept {
    // Preserve the fixed inspection cost when the added section is absent.
    return 12 + std::size_t(values.routePreference.has_value())
           + std::size_t(values.partialRoute.has_value());
}
}
SectionReportUsage inspectSections(const rgn::NavigationProfile& profile,
                                   SectionReportLimits limits) {
    SectionReportUsage used;
    const auto addWork = [](std::uint64_t& target, std::uint64_t count) {
        require(count <= std::numeric_limits<std::uint64_t>::max() - target, Issue::workLimit);
        target += count;
    };
    const auto bytes = [&](std::size_t count, std::size_t width = 1) {
        require(count <= (limits.bytes - used.bytes) / width, Issue::memoryLimit);
        used.bytes += count * width;
    };
    const auto key = [&](std::string_view value, std::uint64_t& work) {
        require(value.size() <= limits.keyBytes, Issue::keyLimit);
        bytes(value.size());
        addWork(work, value.size());
    };
    // P pass keys/W weights/C recipes/G guard nodes: O(P+C) metadata visits,
    // O(1) stack and no copied payload/peer. K characters and G nodes are sized
    // from immutable views/statistics, not scanned. Both snapshots share the
    // SAME report cap before any variable Java report allocation. Descriptors
    // use actual native types, not retired C25 layouts or VM allocation sizes.
    // Native resolution, later copying and host/VM/allocator costs are separate.
    const auto snapshot = [&](const rgn::NavigationConfiguration& configuration) {
        const auto& v = configuration.values();
        addWork(used.valuesWork, sectionWork(v));
        key(v.strategy, used.valuesWork);
        if (v.smoothing) {
            const auto passes = v.smoothing->strategies();
            require(passes.size() <= limits.passes, Issue::collectionLimit);
            addWork(used.valuesWork, passes.size());
            for (const auto& pass : passes)
                key(pass, used.valuesWork);
        }
        if (v.following) {
            const auto& following = *v.following;
            require(following.weights.size() <= limits.weights, Issue::collectionLimit);
            bytes(following.weights.size(), sizeof(double));
            addWork(used.valuesWork, following.weights.size());
            key(following.selection.strategy, used.valuesWork);
            if (following.oriented) {
                key(following.oriented->radial, used.valuesWork);
                key(following.oriented->tangential, used.valuesWork);
                key(following.oriented->facing, used.valuesWork);
            }
        }
        if (v.steeringChoice) {
            const auto* program = std::get_if<rgn::SteeringProgram>(&*v.steeringChoice);
            const auto guards = program ? program->guards() : std::optional<rgn::SteeringGuards>{};
            const auto nodes = guards ? guards->view().nodes.size() : 0;
            const auto choices = program ? program->statistics().choices : 1;
            // NativeChoice.inspect: 1+C+G+K; BoundChoices: G+2C.
            addWork(used.steeringWork, 1);
            for (unsigned int i = 0; i < 3; ++i)
                addWork(used.steeringWork, choices);
            addWork(used.steeringWork, nodes);
            addWork(used.steeringWork, nodes);
            require(used.steeringWork <= limits.steeringWork, Issue::workLimit);
            if (program) {
                bytes(1, sizeof(rgn::SteeringGuardProgram));
                bytes(choices, sizeof(rgn::SteeringRecipeAxes));
                bytes(nodes, sizeof(rgn::SteeringGuardNode));
            }
            for (std::size_t i = 0; i < choices; ++i) {
                const auto recipe = program ? *program->choice(i)
                                            : std::get<rgn::SteeringRecipe>(*v.steeringChoice);
                const auto axes = recipe.axes();
                for (auto value : {axes.radial,
                                   axes.tangential,
                                   axes.linear,
                                   axes.normal,
                                   axes.facing,
                                   axes.drive})
                    if (value)
                        key(*value, used.steeringWork);
                require(used.steeringWork <= limits.steeringWork, Issue::workLimit);
            }
        }
    };
    snapshot(profile.configuration);
    if (profile.repair)
        snapshot(*profile.repair);
    return used;
}
namespace {
jobject number(JNIEnv& env, std::optional<double> value) {
    const auto type = checked(env, env.FindClass("java/util/OptionalDouble"));
    const auto method = checked(env,
                                env.GetStaticMethodID(type,
                                                      value ? "of" : "empty",
                                                      value ? "(D)Ljava/util/OptionalDouble;"
                                                            : "()Ljava/util/OptionalDouble;"));
    const auto result = checked(env,
                                value ? env.CallStaticObjectMethod(type, method, *value)
                                      : env.CallStaticObjectMethod(type, method));
    env.DeleteLocalRef(type);
    return result;
}
jobject continuation(JNIEnv& env, rgn::RecoveryContinuation value) {
    const char* name = nullptr;
    switch (value) {
        case rgn::RecoveryContinuation::stop:
            name = "STOP";
            break;
        case rgn::RecoveryContinuation::replan:
            name = "REPLAN";
            break;
        case rgn::RecoveryContinuation::waitForObservation:
            name = "WAIT_FOR_OBSERVATION";
            break;
    }
    require(name);
    return enumValue(env,
                     "rgn/navigation/execution/NavigationRecovery$Continuation",
                     name,
                     "Lrgn/navigation/execution/NavigationRecovery$Continuation;");
}
jobject recovery(JNIEnv& env, const rgn::NavigationRecoverySettings& value) {
    return construct(
        env,
        "rgn/navigation/execution/NavigationRecovery",
        "(Ljava/util/Optional;Lrgn/navigation/execution/NavigationRecovery$Continuation;Lrgn/navigation/execution/NavigationRecovery$Continuation;Z)V",
        optional(env,
                 value.rejoin
                     ? construct(env,
                                 "rgn/navigation/execution/NavigationRecovery$DeviationLimits",
                                 "(DD)V",
                                 value.rejoin->maximumPositionError,
                                 value.rejoin->maximumVelocityError)
                     : nullptr),
        continuation(env, value.afterDeviation),
        continuation(env, value.afterStaleInput),
        jboolean(value.rejoinDuringPhase));
}
jobject execution(JNIEnv& env, const rgn::MovementExecutionSettings& v) {
    return construct(env,
                     "rgn/navigation/configuration/NavigationSections$Execution",
                     "(DDDDJLjava/util/Optional;)V",
                     v.positionTolerance,
                     v.velocityTolerance,
                     v.timeTolerance,
                     v.maximumStep,
                     static_cast<jlong>(v.maximumSamplingBytes),
                     optional(env, v.recovery ? recovery(env, *v.recovery) : nullptr));
}
jobject steering(JNIEnv& env, const rgn::SteeringSettings& v) {
    const auto settings = construct(
        env,
        "rgn/motion/steering/Steering$Settings",
        "(DDDDLjava/util/OptionalDouble;Lrgn/motion/steering/Steering$PredictionSettings;Lrgn/motion/steering/Steering$RangeSettings;Ljava/util/OptionalDouble;Lrgn/motion/steering/Steering$FacingSettings;)V",
        v.maximumSpeed,
        v.maximumAcceleration,
        v.arrivalRadius,
        v.slowingRadius,
        number(env, v.flee ? std::optional{v.flee->safeDistance} : std::nullopt),
        v.prediction ? construct(env,
                                 "rgn/motion/steering/Steering$PredictionSettings",
                                 "(DLjava/util/OptionalDouble;)V",
                                 v.prediction->maximumPredictionTime,
                                 number(env, v.prediction->maximumTargetAcceleration))
                     : nullptr,
        v.range ? construct(env,
                            "rgn/motion/steering/Steering$RangeSettings",
                            "(DDDD)V",
                            v.range->minimumDistance,
                            v.range->preferredDistance,
                            v.range->maximumDistance,
                            v.range->responseTime)
                : nullptr,
        number(env, v.tangential ? std::optional{v.tangential->speed} : std::nullopt),
        v.facing ? construct(env,
                             "rgn/motion/steering/Steering$FacingSettings",
                             "(DDD)V",
                             v.facing->responseTime,
                             v.facing->maximumAngularSpeed,
                             v.facing->maximumAngularAcceleration)
                 : nullptr);
    return construct(
        env,
        "rgn/navigation/configuration/NavigationSections$SteeringSettings",
        "(Lrgn/motion/steering/Steering$Settings;JJLrgn/motion/steering/Steering$CompositionSettings;Ljava/util/Optional;)V",
        settings,
        static_cast<jlong>(v.maximumTerms),
        static_cast<jlong>(v.maximumScratchBytes),
        construct(env,
                  "rgn/motion/steering/Steering$CompositionSettings",
                  "(Ljava/util/OptionalDouble;Ljava/util/OptionalDouble;)V",
                  number(env, v.plane ? std::optional{v.plane->responseTime} : std::nullopt),
                  number(env, v.rendezvousResponseTime)),
        optional(env,
                 v.spring ? construct(env,
                                      "rgn/motion/steering/Steering$SpringSettings",
                                      "(DDDLjava/util/OptionalDouble;)V",
                                      v.spring->stiffness,
                                      v.spring->damping,
                                      v.spring->maximumInterval,
                                      number(env, v.spring->preferredDistance))
                          : nullptr));
}
jobject avoidance(JNIEnv& env, const rgn::AvoidancePhaseSettings& v) {
    return construct(env,
                     "rgn/navigation/configuration/NavigationSections$Avoidance",
                     "(Lrgn/support/Revision;Lrgn/motion/following/OrientedFollowing$Avoidance;)V",
                     movement::revision(env, v.frame),
                     construct(env,
                               "rgn/motion/following/OrientedFollowing$Avoidance",
                               "(DJI)V",
                               v.trackingError,
                               static_cast<jlong>(v.maximumNeighbors),
                               static_cast<jint>(v.maximumSubdivision)));
}
jobject smoothing(JNIEnv& env, const rgn::SmoothingSettings& v) {
    const auto type = checked(env, env.FindClass("java/util/ArrayList"));
    const auto add = checked(env, env.GetMethodID(type, "add", "(Ljava/lang/Object;)Z"));
    const auto keys = construct(env, "java/util/ArrayList", "()V");
    for (const auto& key : v.strategies()) {
        LocalFrame frame(env, 16);
        if (!frame.valid())
            throw JavaException{};
        env.CallBooleanMethod(keys, add, textValue(env, key));
        pending(env);
    }
    env.DeleteLocalRef(type);
    return construct(env,
                     "rgn/motion/smoothing/PlanSmoothing$Configuration",
                     "(Ljava/util/List;JJJJJJJLjava/util/Optional;Ljava/util/Optional;)V",
                     keys,
                     static_cast<jlong>(v.maximumPasses),
                     static_cast<jlong>(v.maximumAttempts),
                     static_cast<jlong>(v.maximumSpan),
                     static_cast<jlong>(v.maximumModels),
                     static_cast<jlong>(v.maximumFixedJunctions),
                     static_cast<jlong>(v.maximumScratchBytes),
                     static_cast<jlong>(v.maximumOutputBytes),
                     optional(env,
                              v.gradient
                                  ? construct(env,
                                              "rgn/motion/smoothing/PlanSmoothing$Gradient",
                                              "(DDDDJ)V",
                                              v.gradient->fidelityWeight,
                                              v.gradient->step,
                                              v.gradient->maximumDisplacement,
                                              v.gradient->convergenceDistance,
                                              static_cast<jlong>(v.gradient->maximumIterations))
                                  : nullptr),
                     optional(env,
                              v.natural ? construct(env,
                                                    "rgn/motion/smoothing/PlanSmoothing$Natural",
                                                    "(DD)V",
                                                    v.natural->maximumDisplacement,
                                                    v.natural->maximumAccelerationError)
                                        : nullptr));
}
jobject following(JNIEnv& env, const rgn::NavigationFollowingSettings& v) {
    const auto& p = v.selection;
    jobject axes = nullptr;
    if (v.oriented) {
        const auto& a = *v.oriented;
        axes = construct(
            env,
            "rgn/navigation/configuration/NavigationSections$Axes",
            "(Ljava/util/Optional;Ljava/util/Optional;Ljava/lang/String;Lrgn/motion/following/OrientedFollowing$FacingTarget;Ljava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;)V",
            optional(env, a.radial.empty() ? nullptr : textValue(env, a.radial)),
            optional(env, a.tangential.empty() ? nullptr : textValue(env, a.tangential)),
            textValue(env, a.facing),
            enumValue(env,
                      "rgn/motion/following/OrientedFollowing$FacingTarget",
                      a.facingTarget == rgn::PathFacingTarget::translation ? "TRANSLATION"
                                                                           : "INDEPENDENT",
                      "Lrgn/motion/following/OrientedFollowing$FacingTarget;"),
            optional(env, a.tangentNormal ? geometry::vector(env, *a.tangentNormal) : nullptr),
            optional(env, a.facingNormal ? geometry::vector(env, *a.facingNormal) : nullptr),
            optional(env, a.reversalAxis ? geometry::vector(env, *a.reversalAxis) : nullptr),
            optional(env, a.frame ? movement::revision(env, *a.frame) : nullptr));
    }
    const auto adaptive = p.adaptive
                              ? construct(env,
                                          "rgn/motion/following/PathFollowing$AdaptiveSettings",
                                          "(DDD)V",
                                          p.adaptive->minimumLookAheadDistance,
                                          p.adaptive->lookAheadTime,
                                          p.adaptive->maximumLateralAcceleration)
                              : nullptr;
    return construct(
        env,
        "rgn/navigation/configuration/NavigationSections$Following",
        "(Ljava/util/Optional;Ljava/util/List;DDJJJJJJJJLjava/util/Optional;Ljava/util/Optional;ZLjava/util/Optional;)V",
        optional(env, p.strategy.empty() ? nullptr : textValue(env, p.strategy)),
        movement::catalogue::durations(env, v.weights),
        p.lookAheadDistance,
        p.maximumPhaseCost,
        static_cast<jlong>(p.maximumLookAheadPhases),
        static_cast<jlong>(p.maximumModels),
        static_cast<jlong>(p.maximumFixedJunctions),
        static_cast<jlong>(p.maximumCandidates),
        static_cast<jlong>(p.maximumKeyBytes),
        static_cast<jlong>(p.maximumScratchBytes),
        static_cast<jlong>(v.maximumPolicyBytes),
        static_cast<jlong>(p.maximumRecoveryPhases),
        optional(env, axes),
        optional(env, p.avoidance ? avoidance(env, *p.avoidance) : nullptr),
        jboolean(v.useSteeringProgram),
        optional(env, adaptive));
}
}
jobject origin(JNIEnv& env, rgn::ConfigurationOrigin value) {
    const char* name = nullptr;
    switch (value) {
        case rgn::ConfigurationOrigin::common:
            name = "COMMON";
            break;
        case rgn::ConfigurationOrigin::profile:
            name = "PROFILE";
            break;
        case rgn::ConfigurationOrigin::request:
            name = "REQUEST";
            break;
    }
    require(name);
    return enumValue(env,
                     "rgn/navigation/configuration/NavigationRequest$Origin",
                     name,
                     "Lrgn/navigation/configuration/NavigationRequest$Origin;");
}
jobject policy(JNIEnv& env, rgn::NavigationOverridePolicy v) {
    return construct(env,
                     "rgn/internal/jni/navigation/profile/NativeProfile$Policy",
                     "(ZZZZZZZZZZZZZZ)V",
                     jboolean(v.strategy),
                     jboolean(v.search),
                     jboolean(v.checks),
                     jboolean(v.sequence),
                     jboolean(v.execution),
                     jboolean(v.path),
                     jboolean(v.incremental),
                     jboolean(v.steering),
                     jboolean(v.smoothing),
                     jboolean(v.following),
                     jboolean(v.steeringAvoidance),
                     jboolean(v.steeringChoice),
                     jboolean(v.routePreference),
                     jboolean(v.partialRoute));
}
void inspectLimits(const rgn::NavigationSettings& v, ConversionCaps caps, rgn::WorkBudget& work) {
    // K copied bytes, P pass keys, W weights: O(K+P+W) result construction and
    // O(1) JNI references per item. Charge/check all output payload first.
    // JVM containers, scalar records and allocator metadata are separate.
    const auto key = [&](std::string_view text) {
        require(text.size() <= caps.keys, Issue::keyLimit);
        caps.keys -= text.size();
        charge(work, text.size());
    };
    charge(work, sectionWork(v));
    key(v.strategy);
    if (v.smoothing) {
        auto count = v.smoothing->strategies().size();
        require(count <= caps.passes
                    && count <= static_cast<std::size_t>(std::numeric_limits<jint>::max()),
                Issue::collectionLimit);
        caps.passes -= count;
        charge(work, count);
        for (const auto& text : v.smoothing->strategies())
            key(text);
    }
    if (v.following) {
        key(v.following->selection.strategy);
        auto count = v.following->weights.size();
        require(count <= caps.weights
                    && count <= static_cast<std::size_t>(std::numeric_limits<jint>::max()),
                Issue::collectionLimit);
        charge(work, count);
        if (v.following->oriented) {
            key(v.following->oriented->radial);
            key(v.following->oriented->tangential);
            key(v.following->oriented->facing);
        }
    }
}
jobject smoothingValue(JNIEnv& env, const rgn::SmoothingSettings& v) {
    return smoothing(env, v);
}
jobject steeringValue(JNIEnv& env, const rgn::SteeringSettings& v) {
    return steering(env, v);
}
jobject settingsValue(JNIEnv& env, const rgn::NavigationSettings& v) {
    const char* domain = nullptr;
    switch (v.routingDomains) {
        case rgn::NavigationRoutingDomains::ground:
            domain = "GROUND";
            break;
        case rgn::NavigationRoutingDomains::volume:
            domain = "VOLUME";
            break;
        case rgn::NavigationRoutingDomains::groundAndVolume:
            domain = "GROUND_AND_VOLUME";
            break;
    }
    require(domain);
    return construct(
        env,
        "rgn/internal/jni/navigation/profile/NativeProfile$Values",
        "(Ljava/lang/String;Lrgn/navigation/configuration/NavigationRequest$Search;Lrgn/navigation/configuration/NavigationSections$Checks;Lrgn/navigation/configuration/NavigationSections$Sequence;Lrgn/navigation/configuration/NavigationSections$Execution;JLjava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;Lrgn/internal/jni/navigation/profile/NativeProfile$Domains;Ljava/util/Optional;Ljava/util/Optional;)V",
        textValue(env, v.strategy),
        construct(env,
                  "rgn/navigation/configuration/NavigationRequest$Search",
                  "(JJJ)V",
                  static_cast<jlong>(v.search.maximumStates),
                  static_cast<jlong>(v.search.maximumQueuedEntries),
                  static_cast<jlong>(v.search.maximumBytes)),
        construct(env,
                  "rgn/navigation/configuration/NavigationSections$Checks",
                  "(JDD)V",
                  static_cast<jlong>(v.checks.maximumBytes),
                  v.checks.positionTolerance,
                  v.checks.velocityTolerance),
        construct(env,
                  "rgn/navigation/configuration/NavigationSections$Sequence",
                  "(JJJ)V",
                  static_cast<jlong>(v.sequence.maximumPhases),
                  static_cast<jlong>(v.sequence.maximumScratchBytes),
                  static_cast<jlong>(v.sequence.maximumRetainedBytes)),
        execution(env, v.execution),
        static_cast<jlong>(v.maximumPathBytes),
        optional(
            env,
            v.incremental
                ? construct(env,
                            "rgn/navigation/configuration/NavigationSections$IncrementalResources",
                            "(JJ)V",
                            static_cast<jlong>(v.incremental->maximumScratchBytes),
                            static_cast<jlong>(v.incremental->maximumChangedStates))
                : nullptr),
        optional(env, v.steering ? steering(env, *v.steering) : nullptr),
        optional(env, v.smoothing ? smoothing(env, *v.smoothing) : nullptr),
        optional(env, v.following ? following(env, *v.following) : nullptr),
        optional(env, v.steeringAvoidance ? avoidance(env, *v.steeringAvoidance) : nullptr),
        optional(env,
                 v.steeringChoice
                     ? enumValue(env,
                                 "rgn/internal/jni/motion/steering/NativeChoice$Kind",
                                 std::holds_alternative<rgn::SteeringRecipe>(*v.steeringChoice)
                                     ? "RECIPE"
                                     : "PROGRAM",
                                 "Lrgn/internal/jni/motion/steering/NativeChoice$Kind;")
                     : nullptr),
        enumValue(env,
                  "rgn/internal/jni/navigation/profile/NativeProfile$Domains",
                  domain,
                  "Lrgn/internal/jni/navigation/profile/NativeProfile$Domains;"),
        optional(env, v.routePreference ? routePreferenceValue(env, *v.routePreference) : nullptr),
        optional(env, v.partialRoute ? partialRouteValue(env, *v.partialRoute) : nullptr));
}
}

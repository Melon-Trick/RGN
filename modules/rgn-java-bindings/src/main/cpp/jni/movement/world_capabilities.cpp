// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "world_capabilities.h"
#include "context.h"
#include "trajectory.h"
#include "values.h"
#include "../geometry/values.h"
#include "../motion/steering/values.h"
#include "../navigation/profile/values.h"
#include <bit>

namespace rgn_java::jni::movement {
namespace {
using rgn::MovementStatus;
jobject locomotion(JNIEnv& env, const rgn::SteeringLocomotionInput& input) {
    // Fixed record graph: O(1) conversion, no model/geometry/authority copy.
    // VM/allocator/host payloads excluded; queries keep the supplied work/PMR.
    return construct(
        env,
        "rgn/internal/jni/movement/NativeWorldBindings$Locomotion",
        "(Lrgn/movement/Observation;Lrgn/navigation/configuration/NavigationSections$SteeringSettings;Ljava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;DLjava/util/Optional;ZLjava/util/OptionalDouble;)V",
        observation(env, input.observation),
        profile::steeringValue(env, input.limits),
        optional(env, input.facing ? steering::facingValue(env, *input.facing) : nullptr),
        optional(env, input.velocity ? geometry::vector(env, *input.velocity) : nullptr),
        optional(env,
                 input.angularVelocity ? geometry::vector(env, *input.angularVelocity) : nullptr),
        input.duration,
        optional(env, input.guideEndpoint ? state(env, *input.guideEndpoint) : nullptr),
        jboolean(input.passiveTranslation),
        steering::numberValue(env, input.terminalSpeedLimit));
}
jobject typedOptional(JNIEnv& env, jobject input, const char* type) {
    const auto value = optionalValue(env, input);
    if (value) {
        const auto expected = checked(env, env.FindClass(type));
        requireInstance(env, value, expected);
        env.DeleteLocalRef(expected);
    }
    return value;
}
}
WorldCapabilities::WorldCapabilities(JNIEnv& env, jobject value)
    : dispatch_(env, value, "rgn/internal/jni/movement/NativeWorldCallbacks", 192) {
    Record definition(env, value);
    required(env,
             definition.object("steering",
                               "Lrgn/internal/jni/movement/NativeWorldBindings$SteeringHost;"));
    following_ = definition.object("following",
                                   "Lrgn/internal/jni/movement/NativeWorldBindings$FollowingHost;")
                 != nullptr;
    coasting_ = definition.object("coasting",
                                  "Lrgn/internal/jni/movement/NativeWorldBindings$CoastingHost;")
                != nullptr;
    boundary_ = definition.object("boundary",
                                  "Lrgn/internal/jni/movement/NativeWorldBindings$BoundaryHost;")
                != nullptr;
    frame_ = dispatch_.method(
        env,
        "frame",
        "(Lrgn/internal/jni/movement/NativeWorldBindings$Definition;)Lrgn/support/Revision;");
    resolve_ = dispatch_.method(
        env,
        "resolve",
        "(Lrgn/internal/jni/movement/NativeWorldBindings$Definition;Lrgn/internal/jni/movement/NativeWorldBindings$Locomotion;JZ)Lrgn/internal/jni/movement/NativeWorldBindings$Endpoint;");
    validate_ = dispatch_.method(
        env,
        "validate",
        "(Lrgn/internal/jni/movement/NativeWorldBindings$Definition;Lrgn/internal/jni/movement/NativeWorldBindings$Locomotion;Lrgn/movement/MovementModel$Candidate;JZ)Lrgn/movement/MovementWorld$Check;");
    observe_ = dispatch_.method(
        env,
        "observe",
        "(Lrgn/internal/jni/movement/NativeWorldBindings$Definition;Lrgn/movement/Observation;J)Lrgn/internal/jni/movement/NativeWorldBindings$Observed;");
    boundaryCall_ = dispatch_.method(
        env,
        "boundary",
        "(Lrgn/internal/jni/movement/NativeWorldBindings$Definition;Lrgn/internal/jni/movement/NativeWorldBindings$Locomotion;Lrgn/movement/MovementModel$Candidate;JLrgn/support/Revision;)Lrgn/movement/MovementStatus;");
}
rgn::SourceRevision WorldCapabilities::frame() const noexcept {
    return dispatch_.call(rgn::SourceRevision{}, [&](JNIEnv& env, jclass type, jobject value) {
        return readRevision(env, checked(env, env.CallStaticObjectMethod(type, frame_, value)));
    });
}
rgn::MovementEndpointResult WorldCapabilities::resolve(const rgn::SteeringLocomotionInput& input,
                                                       const rgn::MovementModel* model,
                                                       rgn::WorkContext& context) {
    if (model && !coasting_)
        return {MovementStatus::unsupported, rgn::MovementRefusal::capability, {}};
    if (!context.work.consume(1))
        return {MovementStatus::workLimit, {}, {}};
    ModelScope scope(context, nullptr, nullptr, model);
    auto result = dispatch_.call(
        rgn::MovementEndpointResult{MovementStatus::callbackFailure, {}, {}},
        [&](JNIEnv& env, jclass type, jobject value) {
            Record output(env,
                          checked(env,
                                  env.CallStaticObjectMethod(type,
                                                             resolve_,
                                                             value,
                                                             locomotion(env, input),
                                                             scope.query().token(),
                                                             jboolean(model != nullptr))));
            const auto selected = typedOptional(
                env, output.object("state", "Ljava/util/Optional;"), "rgn/movement/State");
            return rgn::MovementEndpointResult{
                movementStatus(env, output.object("detail", "Lrgn/movement/MovementStatus;")),
                readRefusal(env, output.object("refusal", "Lrgn/movement/MovementRefusal;")),
                selected ? std::optional{readState(env, selected)} : std::nullopt};
        });
    result.status = scope.outcome(result.status);
    return result;
}
rgn::MovementBodyCheck WorldCapabilities::validate(const rgn::SteeringLocomotionInput& input,
                                                   const rgn::MovementCandidate& candidateValue,
                                                   rgn::MovementTrajectory& trajectory,
                                                   rgn::WorkContext& context,
                                                   bool coasting) {
    if (coasting && !coasting_)
        return {MovementStatus::unsupported,
                rgn::MovementRefusal::capability,
                {},
                candidateValue.sourceRevision()};
    if (!context.work.consume(1))
        return {MovementStatus::workLimit, {}, {}, candidateValue.sourceRevision()};
    TrajectoryScope scope(trajectory, candidateValue, context);
    auto result = dispatch_.call(
        rgn::MovementBodyCheck{
            MovementStatus::callbackFailure, {}, {}, candidateValue.sourceRevision()},
        [&](JNIEnv& env, jclass type, jobject value) {
            return bodyCheck(env,
                             checked(env,
                                     env.CallStaticObjectMethod(type,
                                                                validate_,
                                                                value,
                                                                locomotion(env, input),
                                                                candidate(env, candidateValue),
                                                                scope.query().token(),
                                                                jboolean(coasting))));
        });
    result.status = scope.outcome(result.status);
    return result;
}
rgn::MovementStatus WorldCapabilities::boundary(const rgn::SteeringLocomotionInput& input,
                                                const rgn::MovementCandidate& candidateValue,
                                                rgn::MovementTrajectory& trajectory,
                                                rgn::SourceRevision permit,
                                                rgn::WorkContext& context) {
    if (!boundary_)
        return MovementStatus::unsupported;
    if (!context.work.consume(1))
        return MovementStatus::workLimit;
    TrajectoryScope scope(trajectory, candidateValue, context);
    auto result = dispatch_.call(
        MovementStatus::callbackFailure, [&](JNIEnv& env, jclass type, jobject value) {
            return movementStatus(env,
                                  checked(env,
                                          env.CallStaticObjectMethod(type,
                                                                     boundaryCall_,
                                                                     value,
                                                                     locomotion(env, input),
                                                                     candidate(env, candidateValue),
                                                                     scope.query().token(),
                                                                     revision(env, permit))));
        });
    return scope.outcome(result);
}
rgn::PathSteeringObservationResult WorldCapabilities::observe(const rgn::MovementObservation& input,
                                                              rgn::WorkContext& context) {
    if (!context.work.consume(1))
        return {MovementStatus::workLimit, {}};
    ModelScope scope(context, nullptr, nullptr);
    auto result = dispatch_.call(
        rgn::PathSteeringObservationResult{MovementStatus::callbackFailure, {}},
        [&](JNIEnv& env, jclass type, jobject value) {
            Record output(
                env,
                checked(
                    env,
                    env.CallStaticObjectMethod(
                        type, observe_, value, observation(env, input), scope.query().token())));
            const auto status =
                movementStatus(env, output.object("detail", "Lrgn/movement/MovementStatus;"));
            std::optional<rgn::PathSteeringObservation> observed;
            if (const auto selected =
                    typedOptional(env,
                                  output.object("snapshot", "Ljava/util/Optional;"),
                                  "rgn/internal/jni/movement/NativeWorldBindings$Snapshot")) {
                Record snapshot(env, selected);
                steering::Reader reader(env, context.work, context.memory, 0);
                const auto target = reader.targetObservation(
                    snapshot.object("target", "Lrgn/motion/steering/Steering$Target;"));
                observed = rgn::PathSteeringObservation{
                    {std::bit_cast<std::uint64_t>(snapshot.wide("body"))},
                    readRevision(env, snapshot.object("source", "Lrgn/support/Revision;")),
                    std::bit_cast<std::uint64_t>(snapshot.wide("version")),
                    steering::readFacing(
                        env,
                        snapshot.object("facing",
                                        "Lrgn/motion/steering/Steering$FacingObservation;")),
                    target.position,
                    target.motion};
                if (const auto prediction =
                        typedOptional(env,
                                      snapshot.object("prediction", "Ljava/util/Optional;"),
                                      "rgn/motion/steering/Steering$Displacement")) {
                    Record p(env, prediction);
                    observed->displacementPrediction = rgn::SteeringDisplacementPrediction{
                        geometry::vector(env, p.object("displacement", "Lrgn/geometry/Vec3;")),
                        p.number("horizon"),
                        steering::readEpoch(
                            env, p.object("epoch", "Lrgn/motion/steering/Steering$Epoch;"))};
                }
                if (const auto facing =
                        typedOptional(env,
                                      snapshot.object("facingTarget", "Ljava/util/Optional;"),
                                      "rgn/motion/steering/Steering$Target"))
                    observed->facingTarget = reader.targetObservation(facing);
            }
            return rgn::PathSteeringObservationResult{status, std::move(observed)};
        });
    result.status = scope.outcome(result.status);
    return result;
}
}

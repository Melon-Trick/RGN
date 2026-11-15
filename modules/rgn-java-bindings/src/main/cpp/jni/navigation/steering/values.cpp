// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "owner.h"
#include "../../movement/values.h"
#include "../../geometry/values.h"
namespace rgn_java::jni::navigation::steering_execution {
jobject report(JNIEnv& env, const Peer* owner, const Facts& facts, bool committed) {
    reserveLocals(env);
    const auto cause = Call::current()->cause();
    const auto resource = facts.resource ? facts.resource
                          : owner        ? owner->resource()
                                         : std::nullopt;
    const auto total = owner ? owner->work.used() : 0;
    jobject outcome = status(env, "INVALID"), preparation{};
    if (facts.capability)
        outcome = movement::publicStatus(env, *facts.capability);
    auto branch = facts.branch;
    if (facts.native) {
        const auto& value = *facts.native;
        outcome = movement::publicStatus(env, value.status);
        if (value.preference.branch)
            branch = value.preference.branch;
        preparation = construct(
            env,
            "rgn/internal/jni/navigation/steering/NativeSteeringExecution$Preparation",
            "(Lrgn/movement/MovementStatus;Lrgn/movement/MovementRefusal;Ljava/util/Optional;JJLjava/util/Optional;)V",
            movement::movementStatus(env, value.status),
            movement::refusal(env, value.refusal),
            optional(env,
                     value.preference.configuration
                         ? steering::preferenceValue(env, value.preference, true)
                         : nullptr),
            static_cast<jlong>(value.preparation.work),
            static_cast<jlong>(value.preparation.peakBytes),
            optional(env,
                     value.avoidedVelocity ? geometry::vector(env, *value.avoidedVelocity)
                                           : nullptr));
    } else if (facts.input)
        outcome = status(env, steering::statusName(*facts.input));
    if (resource)
        outcome = movement::publicStatus(env, *resource);
    if (cause)
        outcome = status(env, "CALLBACK_FAILURE");
    return construct(
        env,
        "rgn/internal/jni/navigation/steering/NativeSteeringExecution$Report",
        "(Lrgn/support/Status;ZLjava/util/Optional;Ljava/util/Optional;Ljava/util/OptionalLong;JJJJJJJLjava/util/Optional;Ljava/util/Optional;)V",
        outcome,
        jboolean(committed),
        optional(env, preparation),
        optional(env, facts.input ? steering::detailValue(env, *facts.input) : nullptr),
        movement::optionalLong(env, branch ? std::optional<std::uint64_t>{*branch} : std::nullopt),
        static_cast<jlong>(total - facts.before),
        static_cast<jlong>(total),
        static_cast<jlong>(owner ? owner->memory.resident() : 0),
        static_cast<jlong>(owner ? owner->memory.peak() : 0),
        static_cast<jlong>(facts.conversion),
        static_cast<jlong>(facts.inputBytes),
        static_cast<jlong>(Peer::handleBytes()),
        optional(env, resource ? movement::movementStatus(env, *resource) : nullptr),
        optional(env, cause));
}
}

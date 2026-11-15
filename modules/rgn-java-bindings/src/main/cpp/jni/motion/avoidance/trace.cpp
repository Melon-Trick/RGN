// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "separation_proof.h"
#include "../../movement/bounds_trajectory.h"
#include "../../support/sequence.h"
#include "rgn_internal_jni_motion_avoidance_NativeAvoidanceTrace.h"
#include <cmath>

namespace rgn_java::jni::avoidance {
namespace {
struct Trace {
    rgn::MovementObservation observation;
    rgn::MovementState terminal;
    rgn::SourceRevision frame;
    std::size_t self;
    double duration, error;
    jobject bounds;
};

Trace readTrace(JNIEnv& env, jobject value, std::size_t actors, rgn::SourceRevision world) {
    Record input(env, value);
    const auto index = input.integer("actorIndex");
    const auto duration = input.number("duration");
    const auto error = input.number("trackingError");
    if (index < 0 || static_cast<std::size_t>(index) >= actors || !std::isfinite(duration)
        || duration <= 0 || !std::isfinite(error) || error < 0)
        throw proof::Refusal{"INVALID"};
    const auto observed =
        movement::readObservation(env, input.object("observation", "Lrgn/movement/Observation;"));
    if (observed.source != world)
        throw proof::Refusal{"STALE"};
    return {observed,
            movement::readState(env, input.object("terminal", "Lrgn/movement/State;")),
            movement::readRevision(env, input.object("frame", "Lrgn/support/Revision;")),
            static_cast<std::size_t>(index),
            duration,
            error,
            input.object("bounds", "Lrgn/motion/avoidance/SeparationProof$BoundsQuery;")};
}

rgn::MovementStatus verify(JNIEnv& env,
                           const rgn::AvoidancePopulation& population,
                           const Trace& trace,
                           const proof::Limits& limits,
                           rgn::WorkContext& context) {
    required(env, trace.bounds);
    // O(1) call-local metadata and borrowed callback. The kernel owns the
    // continuous checks and uses the capped neighbor scratch of this proof.
    movement::BoundsTrajectory trajectory(trace.observation.state,
                                          trace.terminal,
                                          trace.duration,
                                          context,
                                          trace.bounds,
                                          movement::BoundsTrajectory::method(env));
    return rgn::verifyAvoidanceTrace(
               population,
               trace.self,
               trace.observation,
               trajectory,
               {trace.frame, trace.error, limits.neighbors, limits.bytes, limits.subdivision},
               context)
        .status;
}

jobject run(JNIEnv& env, jobject limits, auto prove) {
    return invoke<jobject>(env, [&] {
        navigation::reserveLocals(env);
        const auto report = proof::run(env, limits, prove);
        auto& call = *Call::current();
        const auto cause = call.cause();
        const auto result =
            construct(env,
                      "rgn/internal/jni/motion/avoidance/NativeAvoidanceTrace$Result",
                      "(Lrgn/motion/avoidance/SeparationProof$Report;Ljava/lang/Throwable;)V",
                      report,
                      cause);
        call.resultOwnsCause(cause);
        return result;
    });
}
}
}

using namespace rgn_java::jni;
namespace avoidance = rgn_java::jni::avoidance;

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_avoidance_NativeAvoidanceTrace_verifyShared(
    JNIEnv* env, jclass, jobject snapshot, jobject epoch, jobject trace, jobject limits) {
    return avoidance::run(*env, limits, [&](const auto& bounded, rgn::WorkContext& context) {
        const auto& owner = avoidance::proof::capture(*env, snapshot, epoch);
        if (bounded.members < 1)
            throw avoidance::proof::Refusal{"MEMORY_LIMIT"};
        if (!context.work.consume(1))
            return rgn::MovementStatus::workLimit;
        const auto value = avoidance::readTrace(
            *env, trace, owner.value.source()->observations().size(), *owner.state->world);
        return avoidance::verify(*env, owner.value, value, bounded, context);
    });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_avoidance_NativeAvoidanceTrace_verifyRaw(JNIEnv* env,
                                                                      jclass,
                                                                      jobject metadata,
                                                                      jobject actors,
                                                                      jobject trace,
                                                                      jobject separation,
                                                                      jobject limits) {
    return avoidance::run(*env, limits, [&](const auto& bounded, rgn::WorkContext& context) {
        Sequence sequence(*env);
        const auto size = sequence.count(actors);
        if (size <= 0)
            return rgn::MovementStatus::invalidInput;
        const auto count = static_cast<std::size_t>(size);
        Record input(*env, limits);
        const auto maximum = avoidance::amount(input.wide("maximumActors"));
        if (bounded.members < 1 || count > maximum
            || count > bounded.bytes / sizeof(rgn::NeighborObservation))
            return rgn::MovementStatus::memoryLimit;
        const auto source = avoidance::readSnapshotDescription(*env, metadata);
        if (!context.work.consume(count) || !context.work.consume(1))
            return rgn::MovementStatus::workLimit;
        const auto value = avoidance::readTrace(*env, trace, count, source.world);
        const auto population = avoidance::proof::buildPopulation(
            *env,
            actors,
            separation,
            count,
            source.neighbors,
            source.world,
            {maximum, avoidance::amount(input.wide("maximumLeafActors")), bounded.bytes},
            context);
        return avoidance::verify(*env, population, value, bounded, context);
    });
}

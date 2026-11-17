// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "separation_proof.h"
#include "../../movement/bounds_trajectory.h"
#include "../../support/list_cursor.h"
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

struct JointTrace {
    JointTrace(JNIEnv& env, Trace values, rgn::WorkContext& context, jmethodID query)
        : trace(values), bounds(env, values.bounds), trajectory(trace.observation.state,
                                                                trace.terminal,
                                                                trace.duration,
                                                                context,
                                                                bounds.get(),
                                                                query) {}

    Trace trace;
    GlobalReference bounds;
    movement::BoundsTrajectory trajectory;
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

rgn::MovementStatus verifyTogether(JNIEnv& env,
                                   const PopulationPeer& owner,
                                   jobject values,
                                   const proof::Limits& limits,
                                   rgn::WorkContext& context) {
    using enum rgn::MovementStatus;
    const auto& population = owner.value;
    const auto& source = *population.source();
    const auto actors = source.observations().size();
    const auto count = Sequence(env).count(values);
    if (count < 2 || static_cast<std::size_t>(count) > actors)
        return invalidInput;
    const auto size = static_cast<std::size_t>(count);
    constexpr auto rowBytes = sizeof(JointTrace) + sizeof(rgn::CoordinatedTrace);
    if (size > limits.members || size > limits.bytes / rowBytes)
        return memoryLimit;
    if (!context.work.consume(size))
        return workLimit;

    // G traces: O(G) bounded staging and temporary JNI anchors, with stable
    // state and trajectory addresses. Sequential iteration keeps local refs
    // O(1), excluding callback work and the native continuous sweep.
    std::pmr::vector<JointTrace> roots(&context.memory);
    std::pmr::vector<rgn::CoordinatedTrace> traces(&context.memory);
    roots.reserve(size);
    traces.reserve(size);
    const auto type = checked(env, env.FindClass("rgn/motion/avoidance/AvoidanceTrace$Trace"));
    const auto query = movement::BoundsTrajectory::method(env);
    ListCursor cursor(env, values);
    for (std::size_t i = 0; i < size; ++i) {
        if (!cursor.hasNext())
            return invalidInput;
        LocalFrame frame(env, 32);
        if (!frame.valid())
            throw JavaException{};
        const auto item = cursor.next();
        requireInstance(env, item, type);
        const auto trace = readTrace(env, item, actors, *owner.state->world);
        if (trace.frame != source.description().frame)
            return stale;
        auto& root = roots.emplace_back(env, trace, context, query);
        traces.push_back({trace.self, trace.observation, root.trajectory, trace.error});
    }
    if (cursor.hasNext())
        return invalidInput;
    return rgn::verifyCoordinatedTraces(population, traces, limits.native(), context).status;
}

jobject run(JNIEnv& env, jobject limits, auto prove) {
    return invoke<jobject>(env, [&] {
        navigation::reserveLocals(env);
        return proof::run<true>(env, limits, prove);
    });
}
}
}

using namespace rgn_java::jni;
namespace avoidance = rgn_java::jni::avoidance;

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_avoidance_NativeAvoidanceTrace_verifyTogetherValue(
    JNIEnv* env, jclass, jobject snapshot, jobject epoch, jobject traces, jobject limits) {
    return avoidance::run(*env, limits, [&](const auto& bounded, rgn::WorkContext& context) {
        const auto& owner = avoidance::proof::capture(*env, snapshot, epoch);
        return avoidance::verifyTogether(*env, owner, traces, bounded, context);
    });
}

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

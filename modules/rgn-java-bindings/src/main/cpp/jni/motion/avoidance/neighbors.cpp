// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "population.h"
#include "../../support/sequence.h"
#include "rgn_internal_jni_motion_avoidance_NativeNeighbors.h"
#include <rgn/support/quota_resource.h>
#include <bit>
#include <vector>

namespace rgn_java::jni::avoidance {
namespace {
NeighborsPeer& peer(jlong handle) {
    return *reinterpret_cast<NeighborsPeer*>(static_cast<std::uintptr_t>(handle));
}
constexpr auto controls = sizeof(NeighborsPeer) + sizeof(SourceState);
struct Facts {
    Kind status{Kind::invalidInput};
    std::optional<rgn::NeighborBuildStatistics> native;
    std::shared_ptr<SourceState> state;
    std::size_t conversion{};
    std::size_t handleBytes{controls};
    bool observeResources{true};
};
jobject result(JNIEnv& env, const Facts& facts) {
    navigation::reserveLocals(env);
    auto* call = Call::current();
    const auto cause = call->cause();
    auto kind = facts.status;
    const auto* s = facts.state.get();
    if (facts.observeResources && s && s->work.exhausted())
        kind = Kind::workLimit;
    else if (facts.observeResources && s
             && s->memory.failure() == rgn::NavigationIssue::memoryLimit)
        kind = Kind::memoryLimit;
    else if (facts.observeResources && s
             && s->memory.failure() == rgn::NavigationIssue::allocationFailure)
        kind = Kind::allocationFailure;
    const auto report = construct(
        env,
        "rgn/internal/jni/motion/avoidance/NativeNeighbors$Report",
        "(Lrgn/support/Status;Lrgn/internal/jni/motion/avoidance/NativeNeighbors$Detail;JJJJJLjava/util/Optional;Ljava/util/Optional;)V",
        cause ? status(env, "CALLBACK_FAILURE") : publicStatus(env, kind),
        detail(env, kind),
        static_cast<jlong>(s ? s->work.used() : 0),
        static_cast<jlong>(s ? s->memory.resident() : 0),
        static_cast<jlong>(s ? s->memory.peak() : 0),
        static_cast<jlong>(facts.conversion),
        static_cast<jlong>(facts.handleBytes),
        optional(env, facts.native ? statistics(env, *facts.native) : nullptr),
        optional(env, cause));
    const auto finish = [&](jobject owner) {
        return construct(
            env,
            "rgn/internal/jni/motion/avoidance/NativeNeighbors$Build",
            "(Lrgn/internal/jni/motion/avoidance/NativeNeighbors$Report;Ljava/util/Optional;)V",
            report,
            optional(env, owner));
    };
    const auto output =
        kind == Kind::ready && s && s->source && !cause
            ? publishPeer(env,
                          std::make_unique<NeighborsPeer>(facts.state),
                          [&](jlong handle) {
                              return finish(
                                  construct(env,
                                            "rgn/internal/jni/motion/avoidance/NativeNeighbors",
                                            "(J)V",
                                            handle));
                          })
            : finish(nullptr);
    call->resultOwnsCause(cause);
    return output;
}
}
}
using namespace rgn_java::jni;
namespace avoidance = rgn_java::jni::avoidance;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_avoidance_NativeNeighbors_buildValue(
    JNIEnv* env, jclass, jobject source, jobject actors, jobject limits) {
    return invoke<jobject>(*env, [&] {
        avoidance::Facts facts;
        Record bounded(*env, limits);
        if (avoidance::amount(bounded.wide("maximumHandleBytes")) < avoidance::controls) {
            facts.status = avoidance::Kind::memoryLimit;
            return avoidance::result(*env, facts);
        }
        facts.state = std::make_shared<avoidance::SourceState>(
            avoidance::amount(bounded.wide("work")),
            avoidance::amount(bounded.wide("maximumBytes")));
        auto& state = *facts.state;
        rgn::QuotaResource conversion(avoidance::amount(bounded.wide("maximumInputBytes")),
                                      state.memory);
        try {
            const auto description = avoidance::readDescription(*env, source);
            Sequence list(*env);
            const auto count = list.count(actors);
            if (count < 0)
                throw avoidance::Refusal{avoidance::Kind::invalidInput};
            if (static_cast<std::size_t>(count) > avoidance::amount(bounded.wide("maximumActors")))
                throw avoidance::Refusal{avoidance::Kind::actorLimit};
            if (!state.work.consume(count))
                throw avoidance::Refusal{avoidance::Kind::workLimit};
            std::pmr::vector<rgn::NeighborObservation> input(&conversion);
            input.reserve(count);
            // A actors: O(A) conversion work/payload, O(1) local JNI refs per row.
            // Actual index construction shares this PMR/grant; VM, allocator and
            // native BVH computation costs stay separately accounted.
            for (jint i = 0; i < count; ++i) {
                LocalFrame frame(*env, 48);
                if (!frame.valid())
                    throw JavaException{};
                input.push_back(avoidance::readActor(*env, list.at(actors, i)));
                // O(1) work/state per decoded actor, no second pass or index.
                // This fixed summary enables O(1) world-epoch validation by
                // repeated group proofs. Its control bytes are in sizeof(SourceState);
                // model queries, BVH construction and JVM costs remain separate.
                const auto world = input.back().observation.source;
                if (i == 0)
                    state.world = world;
                else if (state.world && *state.world != world)
                    state.world.reset();
            }
            auto built = rgn::NeighborPopulationBuilder().observations(input).build(
                description,
                {avoidance::amount(bounded.wide("maximumActors")),
                 avoidance::amount(bounded.wide("maximumLeafActors")),
                 avoidance::amount(bounded.wide("maximumRetainedBytes"))},
                state.work,
                state.memory);
            facts.status = built.status;
            facts.native = built.statistics;
            state.source = std::move(built.source);
        } catch (const avoidance::Refusal& error) {
            facts.status = error.status;
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            facts.status = avoidance::Kind::memoryLimit;
        } catch (const std::bad_alloc&) {
            facts.status = avoidance::Kind::allocationFailure;
        }
        facts.conversion = conversion.peak();
        return avoidance::result(*env, facts);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_avoidance_NativeNeighbors_shareValue(
    JNIEnv* env, jclass, jlong handle, jlong bytes) {
    return invoke<jobject>(*env, [&] {
        avoidance::Facts facts;
        facts.handleBytes = sizeof(avoidance::NeighborsPeer);
        facts.observeResources = false;
        if (avoidance::amount(bytes) < sizeof(avoidance::NeighborsPeer))
            facts.status = avoidance::Kind::memoryLimit;
        else {
            facts.state = avoidance::peer(handle).state;
            facts.status = avoidance::Kind::ready;
            facts.native = facts.state->source->statistics();
        }
        return avoidance::result(*env, facts);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_avoidance_NativeNeighbors_inspectValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto& state = *avoidance::peer(handle).state;
        return construct(
            *env,
            "rgn/internal/jni/motion/avoidance/NativeNeighbors$Info",
            "(Lrgn/internal/jni/motion/avoidance/NativeNeighbors$Description;Lrgn/internal/jni/motion/avoidance/NativeNeighbors$Statistics;JJJ)V",
            avoidance::description(*env, state.source->description()),
            avoidance::statistics(*env, state.source->statistics()),
            static_cast<jlong>(state.work.used()),
            static_cast<jlong>(state.memory.resident()),
            static_cast<jlong>(state.memory.peak()));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_avoidance_NativeNeighbors_actorValue(
    JNIEnv* env, jclass, jlong handle, jlong index) {
    return invoke<jobject>(*env, [&] {
        const auto data = avoidance::peer(handle).state->source->observations();
        const auto i = avoidance::amount(index);
        return optional(*env, i < data.size() ? avoidance::actor(*env, data[i]) : nullptr);
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_motion_avoidance_NativeNeighbors_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<bool>(*env, [&] {
        delete &avoidance::peer(handle);
        return true;
    });
}

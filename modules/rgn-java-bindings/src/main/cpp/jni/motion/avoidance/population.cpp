// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "population.h"
#include "rgn_internal_jni_motion_avoidance_NativePopulation.h"
#include "rgn_internal_jni_motion_avoidance_NativeNeighbors.h"
namespace rgn_java::jni::avoidance {
namespace {
PopulationPeer& peer(jlong value) {
    return *reinterpret_cast<PopulationPeer*>(static_cast<std::uintptr_t>(value));
}
jobject built(JNIEnv& env,
              Kind kind,
              std::uint64_t work,
              std::uint64_t total,
              std::optional<rgn::AvoidancePopulation> population = {},
              std::shared_ptr<SourceState> source = {}) {
    const auto report = construct(
        env,
        "rgn/internal/jni/motion/avoidance/NativePopulation$Report",
        "(Lrgn/support/Status;Lrgn/internal/jni/motion/avoidance/NativeNeighbors$Detail;JJJ)V",
        publicStatus(env, kind),
        detail(env, kind),
        static_cast<jlong>(work),
        static_cast<jlong>(total),
        static_cast<jlong>(sizeof(PopulationPeer)));
    const auto finish = [&](jobject owner) {
        return construct(
            env,
            "rgn/internal/jni/motion/avoidance/NativePopulation$Build",
            "(Lrgn/internal/jni/motion/avoidance/NativePopulation$Report;Ljava/util/Optional;)V",
            report,
            optional(env, owner));
    };
    return population ? publishPeer(env,
                                    std::make_unique<PopulationPeer>(std::move(source),
                                                                     std::move(*population)),
                                    [&](jlong handle) {
                                        return finish(construct(
                                            env,
                                            "rgn/internal/jni/motion/avoidance/NativePopulation",
                                            "(J)V",
                                            handle));
                                    })
                      : finish(nullptr);
}
}
}
using namespace rgn_java::jni;
namespace avoidance = rgn_java::jni::avoidance;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_avoidance_NativeNeighbors_prepareValue(
    JNIEnv* env, jclass, jlong handle, jobject settings, jlong bytes) {
    return invoke<jobject>(*env, [&] {
        auto state =
            reinterpret_cast<avoidance::NeighborsPeer*>(static_cast<std::uintptr_t>(handle))->state;
        const auto before = state->work.used();
        if (avoidance::amount(bytes) < sizeof(avoidance::PopulationPeer))
            return avoidance::built(*env, avoidance::Kind::memoryLimit, 0, before);
        auto built = rgn::AvoidancePopulation::prepare(
            avoidance::shareSource(state), avoidance::readSettings(*env, settings), state->work);
        return avoidance::built(*env,
                                built.status,
                                state->work.used() - before,
                                state->work.used(),
                                std::move(built.population),
                                state);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_avoidance_NativePopulation_shareValue(
    JNIEnv* env, jclass, jlong handle, jlong bytes) {
    return invoke<jobject>(*env, [&] {
        const auto& owner = avoidance::peer(handle);
        const auto total = owner.state->work.used();
        if (avoidance::amount(bytes) < sizeof(avoidance::PopulationPeer))
            return avoidance::built(*env, avoidance::Kind::memoryLimit, 0, total);
        return avoidance::built(*env, avoidance::Kind::ready, 0, total, owner.value, owner.state);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_avoidance_NativePopulation_inspectValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto& value = avoidance::peer(handle).value;
        return construct(
            *env,
            "rgn/internal/jni/motion/avoidance/NativePopulation$Info",
            "(Lrgn/internal/jni/motion/avoidance/NativeNeighbors$Description;Lrgn/internal/jni/motion/avoidance/NativePopulation$Settings;Lrgn/internal/jni/motion/avoidance/NativeNeighbors$Statistics;)V",
            avoidance::description(*env, value.source()->description()),
            avoidance::settings(*env, value.settings()),
            avoidance::statistics(*env, value.source()->statistics()));
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_motion_avoidance_NativePopulation_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<bool>(*env, [&] {
        delete &avoidance::peer(handle);
        return true;
    });
}

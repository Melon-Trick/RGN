// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "population.h"
#include "../../movement/values.h"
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
    const auto report =
        construct(env,
                  "rgn/motion/avoidance/AvoidanceSnapshot$PreparationReport",
                  "(Lrgn/support/Status;Lrgn/motion/avoidance/NeighborSnapshot$Detail;JJJ)V",
                  publicStatus(env, kind),
                  detail(env, kind),
                  static_cast<jlong>(work),
                  static_cast<jlong>(total),
                  static_cast<jlong>(sizeof(PopulationPeer)));
    const auto finish = [&](jobject owner) {
        return construct(
            env,
            "rgn/motion/avoidance/AvoidanceSnapshot$Preparation",
            "(Lrgn/motion/avoidance/AvoidanceSnapshot$PreparationReport;Ljava/util/Optional;)V",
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
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_avoidance_NativeNeighbors_prepareValue(JNIEnv* env,
                                                                    jclass,
                                                                    jlong handle,
                                                                    jobject world,
                                                                    jobject separation,
                                                                    jobject projection,
                                                                    jlong bytes) {
    return invoke<jobject>(*env, [&] {
        auto state =
            reinterpret_cast<avoidance::NeighborsPeer*>(static_cast<std::uintptr_t>(handle))->state;
        const auto before = state->work.used();
        if (avoidance::amount(bytes) < sizeof(avoidance::PopulationPeer))
            return avoidance::built(*env, avoidance::Kind::memoryLimit, 0, before);
        if (world) {
            const auto epoch = movement::readRevision(*env, world);
            if (!epoch.identity || !epoch.revision || state->source->observations().empty())
                return avoidance::built(*env, avoidance::Kind::invalidInput, 0, before);
            // O(1) check against the world summarized while decoding the actors.
            // No rescan, extra grant or retained state. Native preparation is separate.
            if (state->world != epoch)
                return avoidance::built(*env, avoidance::Kind::stale, 0, before);
        }
        auto built = rgn::AvoidancePopulation::prepare(
            avoidance::shareSource(state),
            avoidance::readSnapshotSettings(*env, separation, projection),
            state->work);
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
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_avoidance_NativePopulation_shareNeighborsValue(JNIEnv* env,
                                                                            jclass,
                                                                            jlong handle,
                                                                            jlong bytes) {
    return invoke<jobject>(
        *env, [&] { return avoidance::shareSnapshot(*env, avoidance::peer(handle).state, bytes); });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_avoidance_NativePopulation_inspectValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto& value = avoidance::peer(handle).value;
        return construct(
            *env,
            "rgn/internal/jni/motion/avoidance/NativePopulation$Info",
            "(Lrgn/motion/avoidance/NeighborSnapshot$Description;Lrgn/internal/jni/motion/avoidance/NativePopulation$Settings;Lrgn/motion/avoidance/NeighborSnapshot$Statistics;)V",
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

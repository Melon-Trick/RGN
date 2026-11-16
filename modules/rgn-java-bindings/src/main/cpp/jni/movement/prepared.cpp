// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "model.h"
#include "world.h"
#include "values.h"
#include "controls.h"
#include "prepared_controls.h"
#include <algorithm>
#include "rgn_internal_jni_movement_NativePrepared.h"

namespace rgn_java::jni::movement {
namespace {
using rgn::MovementStatus;
struct PreparedPeer {
    std::shared_ptr<const rgn::MovementModel> model;
    World world;
    rgn::MovementPreparation preparation{MovementStatus::invalidInput, {}, {}, {}};
    std::optional<rgn::MovementBodyCheck> check;
    PreparedPeer(JNIEnv& env, jobject callback, std::shared_ptr<const rgn::MovementModel> value)
        : model(std::move(value)), world(env, callback) {}
};
std::size_t preparedBytes() noexcept {
    return sizeof(PreparedPeer) + World::controlBytes() - sizeof(World);
}
std::size_t size(jlong value) {
    if (value < 0)
        throw std::invalid_argument("Negative native preparation quota");
    return static_cast<std::size_t>(value);
}
jobject statistics(JNIEnv& env, rgn::MovementStatistics value) {
    return construct(env,
                     "rgn/movement/preparation/PreparedMovement$Statistics",
                     "(JJ)V",
                     static_cast<jlong>(value.work),
                     static_cast<jlong>(value.peakBytes));
}
jobject report(JNIEnv& env,
               const rgn::MovementPreparation& value,
               const std::optional<rgn::MovementBodyCheck>& check) {
    auto status = publicStatus(env, value.status);
    if (value.status == MovementStatus::refused && value.refusal == rgn::MovementRefusal::collision)
        status = rgn_java::jni::status(env, "COLLISION");
    return construct(
        env,
        "rgn/movement/preparation/PreparedMovement$Report",
        "(Lrgn/support/Status;Lrgn/movement/MovementStatus;Lrgn/movement/MovementRefusal;Ljava/util/Optional;Ljava/util/Optional;Lrgn/movement/preparation/PreparedMovement$Statistics;JJ)V",
        status,
        movementStatus(env, value.status),
        refusal(env, value.refusal),
        optional(env, value.candidate ? candidate(env, *value.candidate) : nullptr),
        optional(env, check ? bodyCheck(env, *check) : nullptr),
        statistics(env, value.statistics),
        static_cast<jlong>(preparedBytes()),
        jlong{0});
}
jobject result(JNIEnv& env,
               const rgn::MovementPreparation& value,
               const std::optional<rgn::MovementBodyCheck>& check,
               std::unique_ptr<PreparedPeer> peer = {}) {
    const auto facts = report(env, value, check);
    auto* call = Call::current();
    const auto cause = call->cause();
    const auto finish = [&](jobject prepared) {
        auto output = construct(
            env,
            "rgn/movement/preparation/PreparedMovement$Result",
            "(Lrgn/movement/preparation/PreparedMovement$Report;Ljava/util/Optional;Ljava/util/Optional;)V",
            facts,
            optional(env, prepared),
            optional(env, cause));
        call->resultOwnsCause(cause);
        return output;
    };
    if (!peer)
        return finish(nullptr);
    return publishPeer(env, std::move(peer), [&](jlong handle) {
        return finish(construct(env, "rgn/internal/jni/movement/NativePrepared", "(J)V", handle));
    });
}
PreparedPeer& peer(jlong handle) {
    return *reinterpret_cast<PreparedPeer*>(static_cast<std::uintptr_t>(handle));
}
}
}
using namespace rgn_java::jni;
namespace movement = rgn_java::jni::movement;
using rgn::MovementStatus;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_movement_NativePrepared_controlsValue(JNIEnv* env,
                                                                                      jclass) {
    return invoke<jobject>(*env, [&] {
        // Constant-size logical payloads. Model programs and shared owner data,
        // JNI local/global references, VM/allocator metadata and PMR are separate.
        const auto report = sizeof(rgn::MovementPreparation)
                            + sizeof(std::optional<rgn::MovementBodyCheck>)
                            + 2 * sizeof(std::size_t);
        const auto sampling = sizeof(rgn::MovementSampling) + sizeof(std::size_t);
        const auto callbacks =
            std::max({movement::World::metadataBytes(),
                      sizeof(rgn::MovementCandidate) + sizeof(rgn::MovementBodyCheck),
                      sizeof(rgn::MovementRequest) + sizeof(rgn::SourceRevision) + sizeof(double)
                          + sizeof(rgn::MovementPoseSample)});
        return generated::copyValue(
            *env,
            movement::PreparedControls{movement::preparedBytes(),
                                       sizeof(rgn::MovementRequest) + sizeof(rgn::MovementChecks)
                                           + 3 * sizeof(std::size_t) + report + 2 * sizeof(jlong),
                                       report,
                                       sampling,
                                       callbacks});
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_movement_NativePrepared_prepareValue(JNIEnv* env,
                                                           jclass,
                                                           jobject model,
                                                           jobject request,
                                                           jobject checks,
                                                           jobject limits,
                                                           jobject callback) {
    return invoke<jobject>(*env, [&] {
        Record bounded(*env, limits);
        Record configured(*env, checks);
        const auto maximumHandle = movement::size(bounded.wide("maximumHandleBytes"));
        const auto scratch = movement::size(bounded.wide("scratchBytes"));
        rgn::WorkBudget work(movement::size(bounded.wide("work")));
        rgn::MovementPreparation failed{MovementStatus::memoryLimit, {}, {}, {}};
        if (maximumHandle < movement::preparedBytes())
            return movement::result(*env, failed, {});
        const auto source =
            readPeer<movement::ModelPeer>(*env, model, "rgn/internal/jni/movement/NativeModel")
                .model;
        std::unique_ptr<movement::PreparedPeer> peer;
        try {
            peer = std::make_unique<movement::PreparedPeer>(*env, callback, source);
            if (Call::current()->failed()) {
                // Capability/pose selection is part of adapting the host.
                // No preparation grant or physical callback has started.
                pending(*env);
                failed.status = MovementStatus::callbackFailure;
                return movement::result(*env, failed, {});
            }
            peer->preparation =
                rgn::prepareMovement(*peer->model,
                                     movement::readRequest(*env, request),
                                     peer->world.value(),
                                     rgn::MovementChecks(scratch,
                                                         configured.number("positionError"),
                                                         configured.number("velocityError")),
                                     work,
                                     *std::pmr::new_delete_resource());
            peer->preparation.status = peer->world.outcome(peer->preparation.status);
            peer->check = peer->world.lastCheck();
            if (peer->preparation.status != MovementStatus::ready)
                peer->preparation.candidate.reset();
            const auto facts = peer->preparation;
            const auto check = peer->check;
            return movement::result(*env,
                                    facts,
                                    check,
                                    facts.status == MovementStatus::ready ? std::move(peer)
                                                                          : nullptr);
        } catch (const std::bad_alloc&) {
            pending(*env);
            failed.status = MovementStatus::allocationFailure;
            failed.statistics.work = work.used();
            return movement::result(*env, failed, {});
        }
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_movement_NativePrepared_inspectValue(JNIEnv* env,
                                                                                     jclass,
                                                                                     jlong handle) {
    return invoke<jobject>(*env, [&] {
        auto& peer = movement::peer(handle);
        return movement::report(*env, peer.preparation, peer.check);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_movement_NativePrepared_sampleValue(
    JNIEnv* env, jclass, jlong handle, jdouble elapsed, jlong maximumWork, jlong maximumScratch) {
    return invoke<jobject>(*env, [&] {
        auto& peer = movement::peer(handle);
        peer.world.reset();
        rgn::WorkBudget work(movement::size(maximumWork));
        auto result = rgn::sampleMovement(*peer.model,
                                          *peer.preparation.candidate,
                                          elapsed,
                                          peer.world.value(),
                                          movement::size(maximumScratch),
                                          work,
                                          *std::pmr::new_delete_resource());
        result.status = peer.world.outcome(result.status);
        auto* call = Call::current();
        const auto cause = call->cause();
        const auto output = construct(
            *env,
            "rgn/movement/preparation/PreparedMovement$Sampling",
            "(Lrgn/support/Status;Lrgn/movement/MovementStatus;Ljava/util/Optional;Lrgn/movement/preparation/PreparedMovement$Statistics;JLjava/util/Optional;)V",
            movement::publicStatus(*env, result.status),
            movement::movementStatus(*env, result.status),
            optional(*env,
                     result.status == MovementStatus::ready ? movement::sample(*env, result.sample)
                                                            : nullptr),
            movement::statistics(*env, result.statistics),
            jlong{0},
            optional(*env, cause));
        call->resultOwnsCause(cause);
        return output;
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_movement_NativePrepared_destroyValue(JNIEnv* env,
                                                                                  jclass,
                                                                                  jlong handle) {
    invoke<jint>(*env, [&] {
        delete &movement::peer(handle);
        return jint{};
    });
}

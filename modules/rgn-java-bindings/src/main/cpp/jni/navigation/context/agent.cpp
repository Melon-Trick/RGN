// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "context.h"
#include "../profile/profile.h"
#include "../../movement/values.h"
#include "../../movement/model.h"
#include "../execution/stop.h"
#include "rgn_internal_jni_navigation_context_NativeAgentRequest.h"

namespace rgn_java::jni::navigation {
RequestPeer& requestPeer(jlong handle) {
    return *reinterpret_cast<RequestPeer*>(static_cast<std::uintptr_t>(handle));
}
}
using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
JNIEXPORT void JNICALL Java_rgn_internal_jni_navigation_context_NativeAgentRequest_profileValue(
    JNIEnv* env, jclass, jlong handle, jobject input) {
    invoke<bool>(*env, [&] {
        const auto profile = readPeer<profile::ProfilePeer>(
                                 *env, input, "rgn/internal/jni/navigation/profile/NativeProfile")
                                 .value;
        navigation::requestPeer(handle).value.usingProfile(profile);
        return true;
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_navigation_context_NativeAgentRequest_worldValue(
    JNIEnv* env, jclass, jlong handle, jobject input) {
    invoke<bool>(*env, [&] {
        auto world = std::make_shared<movement::World>(*env, input);
        if (Call::current()->failed())
            return false;
        auto& peer = navigation::requestPeer(handle);
        // The setter captures the exact World immediately. Keep the previous owner
        // until both references agree; no source Java facade or callback-root list.
        const auto previous = peer.current;
        peer.value.in(movement::shareWorld(world));
        peer.current = std::move(world);
        return true;
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_navigation_context_NativeAgentRequest_planningValue(
    JNIEnv* env, jclass, jlong handle, jobject input) {
    invoke<bool>(*env, [&] {
        auto world = std::make_shared<movement::World>(*env, input);
        if (Call::current()->failed())
            return false;
        auto& peer = navigation::requestPeer(handle);
        const auto previous = peer.snapshot;
        peer.value.planning(movement::shareWorld(world));
        peer.snapshot = std::move(world);
        return true;
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_navigation_context_NativeAgentRequest_afterStopValue(
    JNIEnv* env, jclass, jlong handle, jobject proof, jobject observed, jobject connector) {
    invoke<bool>(*env, [&] {
        navigation::reserveLocals(*env);
        std::optional<rgn::NavigationStop> captured;
        if (const auto value = optionalValue(*env, proof))
            captured = readPeer<navigation::execution::StopPeer>(
                           *env, value, "rgn/internal/jni/navigation/execution/NativeStop")
                           .value;
        std::optional<rgn::NavigationStopConnector> selected;
        if (const auto value = optionalValue(*env, connector)) {
            const auto type = checked(
                *env,
                env->FindClass(
                    "rgn/internal/jni/navigation/context/NativeAgentRequest$StopConnector"));
            requireInstance(*env, value, type);
            Record input(*env, value);
            const auto model =
                readPeer<movement::ModelPeer>(*env,
                                              input.object("model", "Lrgn/movement/MovementModel;"),
                                              "rgn/internal/jni/movement/NativeModel")
                    .model;
            selected = rgn::NavigationStopConnector{model, input.number("duration")};
        }
        const auto observation = movement::readObservation(*env, observed);
        // Fixed metadata and one shared model: O(1) capture, no graph/VM owner
        // directory. Convert/check every input before replacing the old request.
        // Kernel checks proof/freshness now, physics under the terminal's grant.
        navigation::requestPeer(handle).value.afterStop(
            std::move(captured), observation, std::move(selected));
        return true;
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_navigation_context_NativeAgentRequest_endpointValue(
    JNIEnv* env, jclass, jlong handle, jobject input, jobject domain, jboolean goal) {
    invoke<bool>(*env, [&] {
        const auto state = movement::readState(*env, input);
        const auto tag = optionalValue(*env, domain);
        std::optional<rgn::NavigationSourceDomain> selected;
        if (tag) {
            if (enumMatches(*env,
                            tag,
                            "rgn/internal/jni/navigation/context/NativeAgentRequest$Domain",
                            "GROUND",
                            "Lrgn/internal/jni/navigation/context/NativeAgentRequest$Domain;"))
                selected = rgn::NavigationSourceDomain::ground;
            else if (enumMatches(*env,
                                 tag,
                                 "rgn/internal/jni/navigation/context/NativeAgentRequest$Domain",
                                 "VOLUME",
                                 "Lrgn/internal/jni/navigation/context/NativeAgentRequest$Domain;"))
                selected = rgn::NavigationSourceDomain::volume;
            else
                throw std::invalid_argument("Unknown endpoint domain");
        }
        auto& request = navigation::requestPeer(handle).value;
        if (goal) {
            if (selected)
                request.goal(*selected, state);
            else
                request.goal(state);
        } else {
            if (selected)
                request.from(*selected, state);
            else
                request.from(state);
        }
        return true;
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_navigation_context_NativeAgentRequest_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<bool>(*env, [&] {
        delete &navigation::requestPeer(handle);
        return true;
    });
}

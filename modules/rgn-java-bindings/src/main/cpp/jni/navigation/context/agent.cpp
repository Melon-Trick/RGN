// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "context.h"
#include "../profile/profile.h"
#include "../../movement/values.h"
#include "../../movement/model.h"
#include "../execution/stop.h"
#include "../plan/plan.h"
#include "../../support/text.h"
#include "request_controls.h"
#include <rgn/support/quota_resource.h>
#include <cmath>
#include <algorithm>
#include "rgn_internal_jni_navigation_context_NativeAgentRequest.h"

namespace rgn_java::jni::navigation {
RequestPeer& requestPeer(jlong handle) {
    return *reinterpret_cast<RequestPeer*>(static_cast<std::uintptr_t>(handle));
}
jobject stopSetupValue(JNIEnv& env, const RequestPeer::StopSetup& value) {
    return construct(env,
                     "rgn/navigation/execution/NavigationStop$SetupReport",
                     "(Lrgn/support/Status;JJ)V",
                     statusValue(env, value.problem),
                     static_cast<jlong>(value.work),
                     static_cast<jlong>(value.inputBytes));
}
}
using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_context_NativeAgentRequest_controlsValue(JNIEnv* env, jclass) {
    return invoke<jobject>(*env, [&] {
        return generated::copyValue(
            *env,
            navigation::RequestControls{sizeof(navigation::RequestPeer),
                                        sizeof(rgn::MovementState),
                                        sizeof(rgn::SourceRevision),
                                        sizeof(std::array<rgn::SourceRevision, 3>),
                                        movement::World::metadataBytes(),
                                        sizeof(rgn::MovementObservation),
                                        sizeof(rgn::NavigationStopConnector),
                                        navigation::PlanPeer::controlBytes(),
                                        movement::World::controlBytes(),
                                        2 * movement::World::controlBytes(),
                                        sizeof(rgn::NavigationDestination)});
    });
}
JNIEXPORT jlong JNICALL Java_rgn_internal_jni_navigation_context_NativeAgentRequest_profileValue(
    JNIEnv* env, jclass, jlong handle, jobject input) {
    return invoke<jlong>(*env, [&] {
        const auto profile = readPeer<profile::ProfilePeer>(
                                 *env, input, "rgn/internal/jni/navigation/profile/NativeProfile")
                                 .value;
        navigation::requestPeer(handle).value.usingProfile(profile);
        return static_cast<jlong>(profile.repair && profile.repair->values().incremental
                                      ? profile.repair->values().incremental->maximumChangedStates
                                      : 0);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_context_NativeAgentRequest_stopSetupValue(JNIEnv* env,
                                                                           jclass,
                                                                           jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto& value = navigation::requestPeer(handle).stopSetup;
        return optional(*env, value ? navigation::stopSetupValue(*env, *value) : nullptr);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_context_NativeAgentRequest_configureStopValue(
    JNIEnv* env,
    jclass,
    jlong handle,
    jobject proof,
    jobject observed,
    jobject connector,
    jobject configuredLimits,
    jlong maximumInputBytes,
    jboolean resume) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        auto& request = navigation::requestPeer(handle);
        Record limits(*env, configuredLimits);
        rgn::WorkBudget work(navigation::size(limits.wide("maximumWork")));
        const auto cap = navigation::size(maximumInputBytes);
        std::size_t inputBytes{};
        const auto finish = [&](rgn::NavigationProblem problem) {
            request.stopSetup =
                navigation::RequestPeer::StopSetup{problem, work.used(), inputBytes};
            return navigation::stopSetupValue(*env, *request.stopSetup);
        };
        using Issue = rgn::NavigationIssue;
        try {
            const auto selected = optionalValue(*env, connector);
            const auto fixed = sizeof(rgn::MovementObservation)
                               + (selected ? sizeof(rgn::NavigationStopConnector) : 0);
            if (fixed > cap)
                return finish({Issue::memoryLimit});
            inputBytes = fixed;
            std::optional<rgn::NavigationStop> captured;
            std::optional<rgn::NavigationPartialContinuation> continuation;
            if (const auto value = optionalValue(*env, proof)) {
                const auto& peer = readPeer<navigation::execution::StopPeer>(
                    *env, value, "rgn/internal/jni/navigation/execution/NativeStop");
                if (resume) {
                    const auto* partial =
                        std::get_if<rgn::NavigationPartialContinuation>(&peer.value);
                    if (!partial)
                        return finish({Issue::invalidInput});
                    continuation = *partial;
                } else
                    captured = peer.stop();
            }
            const auto observation = movement::readObservation(*env, observed);
            std::optional<rgn::NavigationStopConnector> model;
            if (selected) {
                Record data(*env, selected);
                const auto& profile =
                    readPeer<profile::ProfilePeer>(
                        *env,
                        data.object("profile",
                                    "Lrgn/internal/jni/navigation/profile/NativeProfile;"),
                        "rgn/internal/jni/navigation/profile/NativeProfile")
                        .value;
                const auto duration = data.number("duration");
                if (!std::isfinite(duration) || duration <= 0)
                    return finish({Issue::invalidInput});
                rgn::QuotaResource scratch(cap - fixed, *std::pmr::new_delete_resource());
                const auto key = readText(
                    *env,
                    static_cast<jstring>(data.object("movement", "Ljava/lang/String;")),
                    std::min(cap - fixed, navigation::size(limits.wide("maximumKeyBytes"))),
                    &work,
                    scratch);
                inputBytes += key.size();
                const auto lookup =
                    profile::findModel(profile.configuration, {key.data(), key.size()}, work);
                if (!lookup.model)
                    return finish({.issue = Issue::movement, .movement = lookup.status});
                model = rgn::NavigationStopConnector{lookup.model, duration};
            }
            if (!work.consume(1))
                return finish({Issue::workLimit});
            // O(1) publication after ALL conversions/lookup succeed. Capture the
            // sealed proof/model, not Java/profile owners. Terminal physics and
            // host effects stay with the existing request; no new authority/grant.
            if (resume)
                request.value.resume(std::move(continuation), observation, std::move(model));
            else
                request.value.afterStop(std::move(captured), observation, std::move(model));
            return finish({});
        } catch (const TextError& failure) {
            return finish({failure.failure == TextFailure::workLimit     ? Issue::workLimit
                           : failure.failure == TextFailure::memoryLimit ? Issue::memoryLimit
                                                                         : Issue::invalidInput});
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return finish({Issue::memoryLimit});
        } catch (const std::bad_alloc&) {
            pending(*env);
            return finish({Issue::allocationFailure});
        }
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
                           .stop();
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

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan/plan.h"
#include "session/session.h"
#include "../motion/smoothing/registry.h"
#include "../../motion/smoothing/keys.h"
#include "../movement/values.h"
#include "detail/permissions.h"
#include "rgn_internal_jni_navigation_plan_NativePlan.h"
#include "rgn_internal_jni_navigation_session_NativeSession.h"

namespace rgn_java::jni::navigation {
namespace {
jobject smoothingReport(JNIEnv& env,
                        const rgn::NavigationSmoothing& result,
                        std::size_t conversion,
                        jthrowable registryFailure) {
    const auto& value = result.report;
    const auto& statistics = value.statistics;
    const auto facts =
        construct(env,
                  "rgn/internal/jni/motion/smoothing/NativeSmoothing$Statistics",
                  "(JJJJZJJJLrgn/internal/jni/navigation/plan/NativePlan$SequenceStatistics;)V",
                  static_cast<jlong>(statistics.work),
                  static_cast<jlong>(statistics.attempts),
                  static_cast<jlong>(statistics.shortcuts),
                  static_cast<jlong>(statistics.peakScratchBytes),
                  jboolean(statistics.attemptLimited),
                  static_cast<jlong>(statistics.completedPasses),
                  static_cast<jlong>(statistics.reshapes),
                  static_cast<jlong>(statistics.rejectedReshapes),
                  sequenceStatistics(env, statistics.sequence));
    const auto cause = Call::current()->cause();
    const auto output = construct(
        env,
        "rgn/internal/jni/motion/smoothing/NativeSmoothing$Report",
        "(Lrgn/support/Status;Lrgn/movement/MovementStatus;Lrgn/movement/MovementRefusal;ZLrgn/internal/jni/navigation/NavigationValues$Problem;Lrgn/support/Revision;Lrgn/support/Revision;Lrgn/support/Revision;Ljava/util/Optional;DDZJJLrgn/internal/jni/motion/smoothing/NativeSmoothing$Statistics;Ljava/util/Optional;)V",
        statusValue(env, result.problem),
        movement::movementStatus(env, value.status),
        movement::refusal(env, value.refusal),
        jboolean(result.committed),
        problem(env, result.problem),
        movement::revision(env, value.input),
        movement::revision(env, value.output),
        movement::revision(env, value.permissions),
        optional(env,
                 value.configuration ? movement::revision(env, *value.configuration) : nullptr),
        value.inputCost,
        value.outputCost,
        jboolean(value.changed),
        static_cast<jlong>(result.work),
        static_cast<jlong>(conversion),
        facts,
        optional(env, registryFailure ? registryFailure : cause));
    Call::current()->resultOwnsCause(cause);
    return output;
}
template <class Owner>
jobject smooth(JNIEnv& env, Owner& owner, jobject registry, jobject input, jobject host) {
    reserveLocals(env);
    if (registry && host) {
        raise(env, "java/lang/IllegalArgumentException", "Choose a registry or a HOST pass");
        throw JavaException{};
    }
    auto* registryPeer =
        registry ? &readPeer<smoothing::RegistryPeer>(
                       env, registry, "rgn/internal/jni/motion/smoothing/NativeSmoothingRegistry")
                 : nullptr;
    auto* selected = registryPeer ? &registryPeer->value : nullptr;
    // A public pass can refuse with a cause while the transaction still
    // checks the live world. The first cause stays only until report/exit.
    struct RetireFailure {
        smoothing::RegistryPeer* peer;
        ~RetireFailure() {
            if (peer)
                peer->callbackFailure.reset();
        }
    } retireFailure{registryPeer};
    std::optional<GlobalReference> directFailure;
    auto& callbackFailure = registryPeer ? registryPeer->callbackFailure : directFailure;
    Record values(env, input);
    rgn::WorkBudget work(size(values.wide("work")));
    rgn::QuotaResource memory(size(values.wide("maximumInputBytes")),
                              *std::pmr::new_delete_resource());
    rgn::NavigationSmoothing result;
    const auto fail = [&](rgn::NavigationIssue issue, rgn::MovementStatus detail) {
        result.problem.issue = issue;
        result.problem.movement = detail;
        result.report.status = detail;
    };
    try {
        const auto* sequence = [&] {
            if constexpr (requires { owner.prepared(); })
                return owner.prepared();
            else
                return owner.value->prepared();
        }();
        const auto* configuration = owner.value ? &owner.value->configuration() : nullptr;
        if (!configuration || !configuration->values().smoothing)
            fail(rgn::NavigationIssue::unsupported, rgn::MovementStatus::unsupported);
        else if (!sequence)
            fail(rgn::NavigationIssue::invalidInput, rgn::MovementStatus::invalidInput);
        else {
            const auto permissions =
                movement::readRevision(env, values.object("permissions", "Lrgn/support/Revision;"));
            const auto source =
                movement::readRevision(env, values.object("sequence", "Lrgn/support/Revision;"));
            const auto output =
                movement::readRevision(env, values.object("output", "Lrgn/support/Revision;"));
            const auto current = sequence->revision();
            if (!permissions.identity || !permissions.revision)
                throw detail::PermissionRefusal{rgn::NavigationIssue::invalidInput,
                                                rgn::MovementStatus::invalidInput};
            // Ordinals name models and junctions of an exact sequence. Refuse
            // stale revisions in O(1) before reading any caller-supplied list.
            if (source != current)
                throw detail::PermissionRefusal{rgn::NavigationIssue::stale,
                                                rgn::MovementStatus::stale};
            if (output.identity != current.identity || output.revision <= current.revision)
                throw detail::PermissionRefusal{rgn::NavigationIssue::invalidInput,
                                                rgn::MovementStatus::invalidInput};
            const auto& settings = configuration->values().smoothing;
            const auto permitted =
                detail::readPermissions(env,
                                        *sequence,
                                        values.object("modelPhases", "Ljava/util/List;"),
                                        values.object("fixedJunctions", "Ljava/util/List;"),
                                        settings->maximumModels,
                                        settings->maximumFixedJunctions,
                                        work,
                                        memory,
                                        owner.value->smoothingTransfers());
            // R integrated entries and at most one HOST entry: O(R log R)
            // registry setup, O(R + key bytes) transient native storage, no
            // dependence on phase count. R is the owned fixed catalogue. No
            // Java peer, copied registry or additional setup grant. Registry,
            // VM/allocator controls and callbacks/compilation are excluded from
            // permission PMR counters. An explicit registry can reuse its setup.
            std::optional<rgn::SmoothingRegistry> fallback;
            if (!selected) {
                fallback.emplace();
                if (host
                    && !fallback->add(std::string(rgn_java::hostSmoothingKey),
                                      smoothing::callback(env, host, callbackFailure, false))) {
                    fail(rgn::NavigationIssue::invalidInput, rgn::MovementStatus::invalidInput);
                } else
                    selected = &*fallback;
            }
            if (selected)
                result = owner.value->smooth(*selected,
                                             {permissions,
                                              permitted.models,
                                              permitted.fixed,
                                              source,
                                              values.flag("allowReshape")},
                                             output,
                                             work);
        }
    } catch (const detail::PermissionRefusal& error) {
        fail(error.issue, error.detail);
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        fail(rgn::NavigationIssue::memoryLimit, rgn::MovementStatus::memoryLimit);
    } catch (const std::bad_alloc&) {
        fail(rgn::NavigationIssue::allocationFailure, rgn::MovementStatus::allocationFailure);
    }
    // A nested compiler may only observe bad_alloc from its upstream. Preserve
    // the actual owner quota's refusal, without treating heap failure as a cap.
    if (result.report.status == rgn::MovementStatus::allocationFailure) {
        bool quotaRefused;
        if constexpr (requires { owner.memory.failure(); })
            quotaRefused = owner.memory.failure() == rgn::NavigationIssue::memoryLimit;
        else
            quotaRefused = owner.memory.exhausted();
        if (quotaRefused) {
            result.report.status = rgn::MovementStatus::memoryLimit;
            result.problem.issue = rgn::NavigationIssue::memoryLimit;
            result.problem.movement = rgn::MovementStatus::memoryLimit;
        }
    }
    if constexpr (requires { owner.settled(); })
        owner.settled();
    result.work = work.used();
    const auto failure =
        callbackFailure ? static_cast<jthrowable>(callbackFailure->get()) : nullptr;
    return smoothingReport(env, result, memory.peak(), failure);
}
}
}
using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_plan_NativePlan_smoothValue(
    JNIEnv* env, jclass, jlong handle, jobject registry, jobject input, jobject host) {
    return invoke<jobject>(*env, [&] {
        auto& owner = *reinterpret_cast<navigation::PlanPeer*>(static_cast<std::uintptr_t>(handle));
        if (owner.world)
            owner.world->reset();
        return navigation::smooth(*env, owner, registry, input, host);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_smoothValue(
    JNIEnv* env, jclass, jlong handle, jobject registry, jobject input, jobject host) {
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::sessionPeer(handle);
        owner.begin();
        return navigation::smooth(*env, owner, registry, input, host);
    });
}

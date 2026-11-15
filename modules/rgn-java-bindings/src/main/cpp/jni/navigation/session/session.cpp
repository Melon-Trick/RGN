// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "session.h"
#include "ports.h"
#include "session_ports.h"
#include "../execution/values.h"
#include "../search/changes.h"
#include "../../movement/values.h"
#include "rgn_internal_jni_navigation_context_NativeAgentRequest.h"
#include "rgn_internal_jni_navigation_session_NativeSession.h"
#include <array>
#include <bit>
#include <limits>
#include <vector>

namespace rgn_java::jni::navigation {
SessionPeer& sessionPeer(jlong handle) {
    return *reinterpret_cast<SessionPeer*>(static_cast<std::uintptr_t>(handle));
}
namespace {
constexpr std::size_t handleBytes = sizeof(SessionPeer) + sizeof(rgn::WorkBudget);
const std::size_t updateBytes = movement::World::controlBytes() + sizeof(rgn::WorkBudget);
constexpr std::size_t reanchorBytes = sizeof(rgn::WorkBudget);
jobject optionalDouble(JNIEnv& env, std::optional<double> value) {
    const auto type = checked(env, env.FindClass("java/util/OptionalDouble"));
    const auto method = checked(env,
                                env.GetStaticMethodID(type,
                                                      value ? "of" : "empty",
                                                      value ? "(D)Ljava/util/OptionalDouble;"
                                                            : "()Ljava/util/OptionalDouble;"));
    const auto result = checked(env,
                                value ? env.CallStaticObjectMethod(type, method, *value)
                                      : env.CallStaticObjectMethod(type, method));
    env.DeleteLocalRef(type);
    return result;
}
jobject snapshot(JNIEnv& env, const SessionPeer& owner, const rgn::NavigationSessionReport& value) {
    constexpr std::array phases{"PLANNING", "READY", "NO_PATH", "FAILED", "CANCELLED"};
    const auto search = construct(
        env,
        "rgn/internal/jni/navigation/session/NativeSession$Incremental",
        "(Lrgn/internal/jni/navigation/plan/NativePlan$Search;Lrgn/support/Revision;JJJJ)V",
        searchSnapshot(env, value.search.search),
        movement::revision(env, value.search.graph),
        static_cast<jlong>(value.search.episode),
        static_cast<jlong>(value.search.totalWork),
        static_cast<jlong>(value.search.peakScratchBytes),
        static_cast<jlong>(value.search.pendingChangedStates));
    const auto memory = construct(env,
                                  "rgn/internal/jni/navigation/session/NativeSession$Memory",
                                  "(JJJJJJJJ)V",
                                  static_cast<jlong>(value.peakPathBytes),
                                  static_cast<jlong>(value.peakAssemblyBytes),
                                  static_cast<jlong>(value.sourceResidentBytes),
                                  static_cast<jlong>(value.sourcePeakBytes),
                                  static_cast<jlong>(value.sourceControlBytes),
                                  static_cast<jlong>(value.graphControlBytes),
                                  static_cast<jlong>(value.controlBytes),
                                  static_cast<jlong>(value.peakUpdateBytes));
    return construct(
        env,
        "rgn/internal/jni/navigation/session/NativeSession$Snapshot",
        "(Lrgn/internal/jni/navigation/session/NativeSession$Phase;Lrgn/internal/jni/navigation/session/NativeSession$Incremental;Lrgn/support/Revision;JJLrgn/internal/jni/navigation/plan/NativePlan$SequenceStatistics;Lrgn/internal/jni/navigation/session/NativeSession$Memory;JLrgn/support/Revision;Lrgn/support/Revision;Ljava/util/Optional;Ljava/util/OptionalLong;Ljava/util/OptionalDouble;)V",
        enumValue(env,
                  "rgn/internal/jni/navigation/session/NativeSession$Phase",
                  phases.at(static_cast<std::size_t>(value.phase)),
                  "Lrgn/internal/jni/navigation/session/NativeSession$Phase;"),
        search,
        movement::revision(env, value.source),
        std::bit_cast<jlong>(value.initial.value),
        std::bit_cast<jlong>(value.terminal.value),
        sequenceStatistics(env, value.sequence),
        memory,
        static_cast<jlong>(value.planningWork),
        movement::revision(env, owner.snapshotRevision),
        movement::revision(env, owner.live ? owner.live->revision() : rgn::SourceRevision{}),
        optional(env,
                 value.sourceComposition ? compositionStatistics(env, *value.sourceComposition)
                                         : nullptr),
        movement::optionalLong(env, value.canonicalStateCount),
        optionalDouble(env, value.stopConnectorCost));
}
jobject sessionStatus(JNIEnv& env, const rgn::NavigationSessionReport& value) {
    switch (value.phase) {
        case rgn::NavigationSessionPhase::planning:
            return status(env, "PLANNING");
        case rgn::NavigationSessionPhase::ready:
            return status(env, "READY");
        case rgn::NavigationSessionPhase::noPath:
            return status(env, "NO_PATH");
        case rgn::NavigationSessionPhase::cancelled:
            return status(env, "CANCELLED");
        case rgn::NavigationSessionPhase::failed:
            return value.problem.issue == rgn::NavigationIssue::search
                       ? searchStatusValue(env, value.search.search.status)
                       : statusValue(env, value.problem);
    }
    throw std::logic_error("Unknown session phase");
}
jobject report(JNIEnv& env,
               rgn::NavigationProblem issue,
               const SessionPeer* owner,
               std::optional<rgn::IncrementalCreationStatus> creation = {}) {
    reserveLocals(env);
    const auto native =
        owner && owner->value ? std::optional{owner->value->report()} : std::nullopt;
    // Live-world metadata can itself fail. Convert it before capturing the first
    // cause, so this result owns every callback failure produced by this read.
    const auto facts = native ? snapshot(env, *owner, *native) : nullptr;
    if (native)
        issue = native->problem;
    auto outcome = native ? sessionStatus(env, *native) : statusValue(env, issue);
    if (!native && creation && issue.issue == rgn::NavigationIssue::strategy) {
        // NavigationProblem's strategy field describes static search creation.
        // Preserve the distinct incremental enum; never reinterpret its ordinal.
        constexpr std::array codes{"NATIVE_FAILURE",
                                   "UNSUPPORTED",
                                   "INVALID",
                                   "NATIVE_FAILURE",
                                   "ALLOCATION_FAILURE",
                                   "CALLBACK_FAILURE"};
        outcome = status(env, codes.at(static_cast<std::size_t>(*creation)));
    }
    if (owner && !native && owner->memory.failure() != rgn::NavigationIssue::none) {
        issue = {owner->memory.failure()};
        outcome = statusValue(env, issue);
    }
    if (owner && native && native->phase == rgn::NavigationSessionPhase::failed
        && owner->terminalResource != rgn::NavigationIssue::none) {
        issue = {owner->terminalResource};
        outcome = statusValue(env, issue);
    }
    if (Call::current()->failed())
        outcome = status(env, "CALLBACK_FAILURE");
    return construct(
        env,
        "rgn/internal/jni/navigation/session/NativeSession$Report",
        "(Lrgn/support/Status;Lrgn/internal/jni/navigation/NavigationValues$Problem;JJJJLjava/util/Optional;Ljava/util/Optional;)V",
        outcome,
        problem(env, issue),
        static_cast<jlong>(owner ? owner->work->used() : 0),
        static_cast<jlong>(handleBytes),
        static_cast<jlong>(owner ? owner->memory.resident() : 0),
        static_cast<jlong>(owner ? owner->memory.peak() : 0),
        optional(env, facts),
        optional(env, Call::current()->cause()));
}
jobject ownedReport(JNIEnv& env, SessionPeer& value) {
    const auto output = report(env, {}, &value);
    Call::current()->resultOwnsCause(Call::current()->cause());
    return output;
}
jobject build(JNIEnv& env,
              rgn::NavigationProblem issue,
              rgn::IncrementalCreationStatus creation = rgn::IncrementalCreationStatus::ready,
              std::unique_ptr<SessionPeer> value = {}) {
    constexpr std::array creations{"READY",
                                   "UNKNOWN_STRATEGY",
                                   "INVALID_INPUT",
                                   "INVALID_FACTORY",
                                   "ALLOCATION_FAILURE",
                                   "CALLBACK_FAILURE"};
    const auto facts = report(env, issue, value.get(), creation);
    const bool admitted = value && value->value && !Call::current()->failed();
    const auto finish = [&](jobject owner) {
        return construct(
            env,
            "rgn/internal/jni/navigation/session/NativeSession$Build",
            "(Lrgn/internal/jni/navigation/session/NativeSession$Report;Lrgn/internal/jni/navigation/session/NativeSession$Creation;Ljava/util/Optional;)V",
            facts,
            enumValue(env,
                      "rgn/internal/jni/navigation/session/NativeSession$Creation",
                      creations.at(static_cast<std::size_t>(creation)),
                      "Lrgn/internal/jni/navigation/session/NativeSession$Creation;"),
            optional(env, owner));
    };
    const auto output =
        admitted ? publishPeer(env,
                               std::move(value),
                               [&](jlong address) {
                                   return finish(construct(
                                       env,
                                       "rgn/internal/jni/navigation/session/NativeSession",
                                       "(J)V",
                                       address));
                               })
                 : finish(nullptr);
    Call::current()->resultOwnsCause(Call::current()->cause());
    return output;
}
jobject mutation(JNIEnv& env, SessionPeer& owner, const rgn::NavigationSessionUpdate& value) {
    constexpr std::array dispositions{
        "ACCEPTED", "BUSY", "TERMINAL", "INVALID_UPDATE", "REQUIRES_RESTART", "REFUSED"};
    auto outcome =
        value.problem.issue != rgn::NavigationIssue::none ? statusValue(env, value.problem)
        : value.search.status == rgn::IncrementalUpdateStatus::accepted ? status(env, "READY")
        : value.search.status == rgn::IncrementalUpdateStatus::busy
            ? status(env, "REFUSED")
            : searchStatusValue(env, value.search.problem);
    if (owner.memory.failure() != rgn::NavigationIssue::none && !value.committed)
        outcome = statusValue(env, rgn::NavigationProblem{owner.memory.failure()});
    const auto current = report(env, {}, &owner);
    if (Call::current()->failed())
        outcome = status(env, "CALLBACK_FAILURE");
    const auto output = construct(
        env,
        "rgn/internal/jni/navigation/session/NativeSession$Mutation",
        "(Lrgn/support/Status;Lrgn/navigation/search/IncrementalQuery$Disposition;Lrgn/navigation/search/SearchQuery$Phase;ZJLrgn/internal/jni/navigation/NavigationValues$Problem;Lrgn/internal/jni/navigation/session/NativeSession$Report;)V",
        outcome,
        enumValue(env,
                  "rgn/navigation/search/IncrementalQuery$Disposition",
                  dispositions.at(static_cast<std::size_t>(value.search.status)),
                  "Lrgn/navigation/search/IncrementalQuery$Disposition;"),
        searchPhaseValue(env, value.search.problem),
        static_cast<jboolean>(value.committed),
        static_cast<jlong>(value.work),
        problem(env, value.problem),
        current);
    Call::current()->resultOwnsCause(Call::current()->cause());
    return output;
}
rgn::NavigationSessionUpdate refused(rgn::NavigationIssue issue) {
    const auto search = issue == rgn::NavigationIssue::memoryLimit
                            ? rgn::SearchStatus::memoryLimit
                            : rgn::SearchStatus::callbackFailure;
    return {{rgn::IncrementalUpdateStatus::refused, search, 0}, false, {issue}, 0};
}
template <class Apply>
jobject reanchorOperation(JNIEnv& env, SessionPeer& owner, jobject limits, Apply&& apply) {
    reserveLocals(env);
    owner.begin();
    Record bounded(env, limits);
    if (size(bounded.wide("maximumControlBytes")) < reanchorBytes)
        return mutation(env, owner, refused(rgn::NavigationIssue::memoryLimit));
    auto work = std::make_unique<rgn::WorkBudget>(size(bounded.wide("work")));
    if (!work->consume(size(bounded.wide("consumed"))))
        return mutation(env, owner, refused(rgn::NavigationIssue::workLimit));
    const auto result = apply(*work);
    // Same retained grant protocol for ordinary and observed-stop reanchoring.
    // Adopt on commit before building Java values, including post-commit failure.
    if (result.committed)
        owner.work = std::move(work);
    owner.settled();
    return mutation(env, owner, result);
}
}
}
using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_context_NativeAgentRequest_sessionValue(
    JNIEnv* env, jclass, jlong handle, jobject revisions, jobject limits) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        Record bounded(*env, limits), stamps(*env, revisions);
        if (navigation::size(bounded.wide("maximumHandleBytes")) < navigation::handleBytes)
            return navigation::build(*env, {rgn::NavigationIssue::memoryLimit});
        auto owner = std::make_unique<navigation::SessionPeer>(
            navigation::requestPeer(handle),
            navigation::size(bounded.wide("work")),
            navigation::size(bounded.wide("maximumBytes")));
        if (!owner->work->consume(navigation::size(bounded.wide("consumedWork"))))
            return navigation::build(*env,
                                     {rgn::NavigationIssue::workLimit},
                                     rgn::IncrementalCreationStatus::ready,
                                     std::move(owner));
        owner->begin();
        if (owner->snapshot)
            owner->snapshotRevision = owner->snapshot->revision();
        auto result = owner->input.openSession(
            {movement::readRevision(*env, stamps.object("source", "Lrgn/support/Revision;")),
             movement::readRevision(*env, stamps.object("graph", "Lrgn/support/Revision;")),
             movement::readRevision(*env, stamps.object("request", "Lrgn/support/Revision;"))},
            *owner->work,
            owner->memory);
        owner->value = std::move(result.session);
        owner->settled();
        return navigation::build(*env, result.problem, result.strategy, std::move(owner));
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_session_NativeSession_controlsValue(JNIEnv* env, jclass) {
    return invoke<jobject>(*env, [&] {
        return construct(*env,
                         "rgn/internal/jni/navigation/session/NativeSession$Controls",
                         "(JJJ)V",
                         static_cast<jlong>(navigation::handleBytes),
                         static_cast<jlong>(navigation::updateBytes),
                         static_cast<jlong>(navigation::reanchorBytes));
    });
}
JNIEXPORT jlong JNICALL
Java_rgn_internal_jni_navigation_session_NativeSession_admissionBytesValue(JNIEnv* env, jclass) {
    return invokeValue<jlong>(*env, [] { return static_cast<jlong>(sizeof(rgn::WorkBudget)); });
}
JNIEXPORT jlong JNICALL
Java_rgn_internal_jni_navigation_session_NativeSession_pathStepBytesValue(JNIEnv* env, jclass) {
    return invokeValue<jlong>(*env, [] { return static_cast<jlong>(sizeof(rgn::SearchPathStep)); });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_reportValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(
        *env, [&] { return navigation::ownedReport(*env, navigation::sessionPeer(handle)); });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_advanceValue(
    JNIEnv* env, jclass, jlong handle, jlong steps) {
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::sessionPeer(handle);
        owner.begin();
        owner.value->advance(navigation::size(steps));
        owner.settled();
        return navigation::ownedReport(*env, owner);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_cancelValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::sessionPeer(handle);
        owner.value->cancel();
        owner.settled();
        return navigation::ownedReport(*env, owner);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_session_NativeSession_updateValue(JNIEnv* env,
                                                                   jclass,
                                                                   jlong handle,
                                                                   jobject world,
                                                                   jobject changes,
                                                                   jobject request,
                                                                   jobject initial,
                                                                   jobject limits) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        auto& owner = navigation::sessionPeer(handle);
        owner.begin();
        Record bounded(*env, limits);
        if (navigation::size(bounded.wide("maximumControlBytes")) < navigation::updateBytes)
            return navigation::mutation(
                *env, owner, navigation::refused(rgn::NavigationIssue::memoryLimit));
        const auto batch = readPeer<navigation::ChangesPeer>(
                               *env, changes, "rgn/internal/jni/navigation/search/NativeChanges")
                               .value;
        auto snapshot = std::make_shared<movement::World>(*env, world);
        auto work = std::make_unique<rgn::WorkBudget>(navigation::size(bounded.wide("work")));
        // Prefix conversion and the retained mutation share one logical grant.
        // O(1) debit; the native episode keeps both the original limit and usage.
        if (!work->consume(navigation::size(bounded.wide("consumed"))))
            return navigation::mutation(
                *env, owner, navigation::refused(rgn::NavigationIssue::workLimit));
        const auto revision = snapshot->revision();
        if (Call::current()->failed())
            return navigation::mutation(
                *env, owner, navigation::refused(rgn::NavigationIssue::callbackFailure));
        const auto type = checked(*env, env->FindClass("java/util/OptionalLong"));
        const auto present = checked(*env, env->GetMethodID(type, "isPresent", "()Z"));
        const auto hasInitial = env->CallBooleanMethod(initial, present);
        pending(*env);
        std::optional<rgn::SearchState> anchor;
        if (hasInitial) {
            const auto get = checked(*env, env->GetMethodID(type, "getAsLong", "()J"));
            const auto id = env->CallLongMethod(initial, get);
            pending(*env);
            anchor = rgn::SearchState{std::bit_cast<std::uint64_t>(id)};
        }
        const auto next = movement::readRevision(*env, request);
        const auto interface = movement::shareWorld(snapshot);
        const auto result = anchor ? owner.value->update(interface, batch, *anchor, next, *work)
                                   : owner.value->update(interface, batch, next, *work);
        // A committed native episode retains this exact grant even if later
        // preparation fails. Adopt before allocating/publishing any Java result.
        // Old owners stay alive until native update stops borrowing them.
        if (result.committed) {
            owner.work = std::move(work);
            owner.snapshot = std::move(snapshot);
            owner.snapshotRevision = revision;
        }
        owner.settled();
        return navigation::mutation(*env, owner, result);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_reanchorValue(
    JNIEnv* env, jclass, jlong handle, jlong initial, jobject request, jobject limits) {
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::sessionPeer(handle);
        return navigation::reanchorOperation(*env, owner, limits, [&](rgn::WorkBudget& work) {
            return owner.value->reanchor({std::bit_cast<std::uint64_t>(initial)},
                                         movement::readRevision(*env, request),
                                         work);
        });
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_session_NativeSession_reanchorStoppedValue(
    JNIEnv* env, jclass, jlong handle, jobject departure, jobject request, jobject limits) {
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::sessionPeer(handle);
        return navigation::reanchorOperation(*env, owner, limits, [&](rgn::WorkBudget& work) {
            Record input(*env, departure);
            const auto value = input.object("connector", "Ljava/util/OptionalLong;");
            const auto type = checked(*env, env->FindClass("java/util/OptionalLong"));
            const auto present = checked(*env, env->GetMethodID(type, "isPresent", "()Z"));
            const auto hasConnector = env->CallBooleanMethod(value, present);
            pending(*env);
            std::optional<rgn::SearchAction> action;
            if (hasConnector) {
                const auto getter = checked(*env, env->GetMethodID(type, "getAsLong", "()J"));
                const auto id = env->CallLongMethod(value, getter);
                pending(*env);
                action = rgn::SearchAction{std::bit_cast<std::uint64_t>(id)};
            }
            return owner.value->reanchorFromStop(
                {movement::readObservation(
                     *env, input.object("observation", "Lrgn/movement/Observation;")),
                 {std::bit_cast<std::uint64_t>(input.wide("anchor"))},
                 action},
                movement::readRevision(*env, request),
                work);
        });
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_sequenceValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        return navigation::preparedSequence(*env,
                                            navigation::sessionPeer(handle).value->prepared());
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_phaseValue(
    JNIEnv* env, jclass, jlong handle, jlong index) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        return navigation::preparedPhase(
            *env, navigation::sessionPeer(handle).value->prepared(), navigation::size(index));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_pathValue(
    JNIEnv* env, jclass, jlong handle, jlong maximumSteps, jlong maximumBytes) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        auto& owner = navigation::sessionPeer(handle);
        owner.begin();
        const auto requiredSteps = owner.value->report().search.search.pathSize;
        auto outcome = status(*env, "PLANNING");
        std::pmr::vector<rgn::SearchPathStep> path(&owner.memory);
        bool copied = false;
        if (owner.value->report().phase != rgn::NavigationSessionPhase::ready)
            outcome = navigation::sessionStatus(*env, owner.value->report());
        else if (requiredSteps > navigation::size(maximumSteps)
                 || requiredSteps > navigation::size(maximumBytes) / sizeof(rgn::SearchPathStep)
                 || requiredSteps > static_cast<std::size_t>(std::numeric_limits<jint>::max()))
            outcome = status(*env, "MEMORY_LIMIT");
        else {
            try {
                path.resize(requiredSteps);
                const auto result = owner.value->copyPath(path);
                constexpr std::array codes{
                    "READY", "PLANNING", "MEMORY_LIMIT", "WORK_LIMIT", "STALE"};
                outcome = status(*env, codes.at(static_cast<std::size_t>(result)));
                if (result == rgn::SearchCopyStatus::notReady)
                    outcome = owner.value->report().phase == rgn::NavigationSessionPhase::ready
                                  ? status(*env, "NATIVE_FAILURE")
                                  : navigation::sessionStatus(*env, owner.value->report());
                copied = result == rgn::SearchCopyStatus::copied;
            } catch (const rgn::QuotaResource::LimitExceeded&) {
                outcome = status(*env, "MEMORY_LIMIT");
            } catch (const std::bad_alloc&) {
                outcome = status(*env, "ALLOCATION_FAILURE");
            }
        }
        owner.settled();
        const auto list = construct(
            *env, "java/util/ArrayList", "(I)V", static_cast<jint>(copied ? requiredSteps : 0));
        if (copied) {
            const auto type = checked(*env, env->FindClass("java/util/ArrayList"));
            const auto add = checked(*env, env->GetMethodID(type, "add", "(Ljava/lang/Object;)Z"));
            // N immutable path records: O(N) conversion and capped temporary PMR,
            // O(1) JNI locals per record. No retained second path or new grant.
            // Native copyPath owns its work; JVM/allocator metadata excluded.
            for (const auto& step : path) {
                LocalFrame frame(*env, 32);
                checked(*env, frame.valid());
                env->CallBooleanMethod(
                    list,
                    add,
                    construct(*env,
                              "rgn/navigation/session/NavigationSession$PathStep",
                              "(JLjava/util/OptionalLong;)V",
                              std::bit_cast<jlong>(step.state.value),
                              movement::optionalLong(*env,
                                                     step.action ? std::optional{step.action->value}
                                                                 : std::nullopt)));
                pending(*env);
            }
        }
        const auto facts = navigation::report(*env, {}, &owner);
        if (Call::current()->failed())
            outcome = status(*env, "CALLBACK_FAILURE");
        const auto result = construct(
            *env,
            "rgn/internal/jni/navigation/session/NativeSession$Path",
            "(Lrgn/support/Status;Lrgn/internal/jni/navigation/session/NativeSession$Report;JLjava/util/List;)V",
            outcome,
            facts,
            static_cast<jlong>(requiredSteps),
            list);
        Call::current()->resultOwnsCause(Call::current()->cause());
        return result;
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_portsValue(
    JNIEnv* env, jclass, jlong handle, jlong credits, jlong bytes) {
    return invoke<jobject>(*env, [&] {
        const auto ports = navigation::sessionPeer(handle).value->sourcePorts();
        rgn::WorkBudget work(navigation::size(credits));
        const bool memory =
            ports.size() <= navigation::size(bytes) / sizeof(jlong)
            && ports.size() <= static_cast<std::size_t>(std::numeric_limits<jsize>::max());
        const bool admitted = memory && work.consume(ports.size());
        const auto array =
            checked(*env, env->NewLongArray(static_cast<jsize>(admitted ? ports.size() : 0)));
        // K IDs: O(K) writes, O(1) stack/local references; Java storage is bounded
        // by caller output bytes. Inspection never renews the planning grant.
        if (admitted)
            for (std::size_t i = 0; i < ports.size(); ++i) {
                const auto id = std::bit_cast<jlong>(ports[i].value);
                env->SetLongArrayRegion(array, static_cast<jsize>(i), 1, &id);
                pending(*env);
            }
        return construct(*env,
                         "rgn/internal/jni/navigation/session/NativeSession$Ports",
                         "(Lrgn/support/Status;J[J)V",
                         status(*env,
                                !memory    ? "MEMORY_LIMIT"
                                : admitted ? "READY"
                                           : "WORK_LIMIT"),
                         static_cast<jlong>(work.used()),
                         array);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_mixedPortsValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto& session = *navigation::sessionPeer(handle).value;
        const auto ids = session.sourcePorts();
        // Two directed crossings, four declared ports: fixed O(1) metadata,
        // no graph traversal, new grant or retained copy of a port table.
        if (ids.size() != 4)
            throw std::invalid_argument("Mixed session requires two captured crossings");
        const auto crossing = [&](std::size_t offset) {
            return navigation::MixedCrossing{ids[offset], ids[offset + 1]};
        };
        return generated::copyValue(
            *env, navigation::MixedPorts{session.report().source, crossing(0), crossing(2)});
    });
}
JNIEXPORT jboolean JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jboolean>(*env, [&] {
        auto& owner = navigation::sessionPeer(handle);
        // Check the actual owner and its pending command in O(1) without
        // converting a report or calling the host. Only success consumes it.
        if (!navigation::execution::released(owner.executionView()))
            return JNI_FALSE;
        delete &owner;
        return JNI_TRUE;
    });
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "program_source.h"
#include "../session/session.h"
#include "../execution/values.h"
#include "../../motion/steering/registry.h"
#include "../../movement/values.h"
#include "../detail/permissions.h"
#include "rgn_internal_jni_navigation_session_NativeSession.h"

namespace rgn_java::jni::navigation::following {
namespace {
jobject report(JNIEnv& env,
               const SessionPeer& owner,
               const rgn::NavigationAdmission& result,
               std::uint64_t work,
               std::size_t conversion) {
    reserveLocals(env);
    const auto cause = Call::current()->cause();
    jobject following{};
    if (result.following) {
        const auto& value = *result.following;
        const auto& stats = value.statistics;
        following = construct(
            env,
            "rgn/internal/jni/navigation/following/NativeFollowing$Report",
            "(Lrgn/support/Revision;Lrgn/support/Revision;Lrgn/support/Revision;Lrgn/support/Revision;Lrgn/movement/MovementStatus;JJJJ)V",
            movement::revision(env, value.input),
            movement::revision(env, value.policy),
            movement::revision(env, value.permissions),
            movement::revision(env, value.configuration),
            movement::movementStatus(env, value.status),
            static_cast<jlong>(stats.work),
            static_cast<jlong>(stats.residentBytes),
            static_cast<jlong>(stats.peakBytes),
            static_cast<jlong>(stats.quotaControlBytes));
    }
    const auto output = construct(
        env,
        "rgn/internal/jni/navigation/following/NativeFollowing$Result",
        "(Lrgn/internal/jni/navigation/execution/NativeExecution$Admission;Ljava/util/Optional;J)V",
        execution::admission(env, owner, result, work, false),
        optional(env, following),
        static_cast<jlong>(conversion));
    Call::current()->resultOwnsCause(cause);
    return output;
}
rgn::NavigationAdmission prepare(JNIEnv& env,
                                 SessionPeer& owner,
                                 const std::shared_ptr<steering::RegistryState>& state,
                                 jobject execution,
                                 Record& values,
                                 Record& limits,
                                 rgn::WorkBudget& work,
                                 std::pmr::memory_resource& memory) {
    const auto& config = owner.value->configuration().values();
    if (!config.following || !config.steering)
        throw detail::PermissionRefusal{rgn::NavigationIssue::unsupported,
                                        rgn::MovementStatus::unsupported};
    const auto input =
        movement::readRevision(env, values.object("sequence", "Lrgn/support/Revision;"));
    rgn::NavigationFollowingInput request{
        std::shared_ptr<const rgn::SteeringRegistry>(state, &state->value),
        {movement::readRevision(env, values.object("permissions", "Lrgn/support/Revision;")),
         input,
         {},
         {}},
        movement::readRevision(env, values.object("policy", "Lrgn/support/Revision;")),
        {}};
    const auto identity = movement::readRevision(env, execution);
    const auto* sequence = owner.value->prepared();
    // Native authority/not-ready precedence survives transfer of the sequence.
    // Do not reconstruct permissions from an inspection or an earlier DTO.
    if (!sequence)
        return owner.value->follow(identity, std::move(request), work);
    if (sequence->revision() != input)
        throw detail::PermissionRefusal{rgn::NavigationIssue::invalidInput,
                                        rgn::MovementStatus::invalidInput};
    const auto& selection = config.following->selection;
    const auto permitted =
        detail::readPermissions(env,
                                *sequence,
                                values.object("modelPhases", "Ljava/util/List;"),
                                values.object("fixedJunctions", "Ljava/util/List;"),
                                selection.maximumModels,
                                selection.maximumFixedJunctions,
                                work,
                                memory);
    request.permissions.models = permitted.models;
    request.permissions.fixedJunctions = permitted.fixed;
    if (const auto callback = optionalValue(env, values.object("source", "Ljava/util/Optional;"))) {
        const auto expected = checked(
            env, env.FindClass("rgn/internal/jni/navigation/following/NativeFollowing$Source"));
        requireInstance(env, callback, expected);
        env.DeleteLocalRef(expected);
        // Actual shared-control allocation is charged to the retained session
        // PMR, which outlives the admitted policy, including weak ownership.
        request.programSource = std::allocate_shared<ProgramSource>(
            std::pmr::polymorphic_allocator<ProgramSource>{&owner.memory},
            env,
            callback,
            *config.steering,
            size(limits.wide("maximumSourceBytes")),
            selection.maximumKeyBytes);
    }
    return owner.value->follow(identity, std::move(request), work);
}
}
}
using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
namespace following = rgn_java::jni::navigation::following;
namespace steering = rgn_java::jni::steering;
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_session_NativeSession_followValue(JNIEnv* env,
                                                                   jclass,
                                                                   jlong handle,
                                                                   jobject registry,
                                                                   jobject execution,
                                                                   jobject input,
                                                                   jobject limits) {
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::sessionPeer(handle);
        owner.begin();
        auto state = readPeer<steering::RegistryPeer>(
                         *env, registry, "rgn/internal/jni/motion/steering/NativeRegistry")
                         .state;
        Record bounded(*env, limits), values(*env, input);
        rgn::QuotaResource memory(navigation::size(bounded.wide("maximumInputBytes")),
                                  *std::pmr::new_delete_resource());
        std::unique_ptr<rgn::WorkBudget> work;
        rgn::NavigationAdmission result{rgn::NavigationAdmissionStatus::refused,
                                        {rgn::NavigationIssue::invalidInput}};
        const auto fail = [&](rgn::NavigationIssue issue, rgn::MovementStatus detail) {
            result.problem.issue = issue;
            result.problem.movement = detail;
        };
        try {
            if (navigation::size(bounded.wide("maximumControlBytes")) < sizeof(rgn::WorkBudget))
                fail(rgn::NavigationIssue::memoryLimit, rgn::MovementStatus::memoryLimit);
            else {
                work = std::make_unique<rgn::WorkBudget>(navigation::size(bounded.wide("work")));
                result = following::prepare(
                    *env, owner, state, execution, values, bounded, *work, memory);
            }
        } catch (const navigation::detail::PermissionRefusal& error) {
            fail(error.issue, error.detail);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            fail(rgn::NavigationIssue::memoryLimit, rgn::MovementStatus::memoryLimit);
        } catch (const std::bad_alloc&) {
            fail(rgn::NavigationIssue::allocationFailure, rgn::MovementStatus::allocationFailure);
        }
        const auto used = work ? work->used() : 0;
        // Native commit alone transfers grant lifetime, including post-commit
        // callback/publication failure. Refusal never replaces the old grant.
        if (result.committed)
            owner.executionWork = std::move(work);
        owner.settled();
        return following::report(*env, owner, result, used, memory.peak());
    });
}

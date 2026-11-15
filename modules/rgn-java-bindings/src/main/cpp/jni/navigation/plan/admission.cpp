// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"
#include "../execution/values.h"
#include "../following/detail/input.h"
#include "../following/values.h"
#include "../../movement/values.h"
#include "rgn_internal_jni_navigation_plan_NativePlan.h"

using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
namespace execution = rgn_java::jni::navigation::execution;
namespace following = rgn_java::jni::navigation::following;
namespace movement = rgn_java::jni::movement;
namespace steering = rgn_java::jni::steering;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_plan_NativePlan_followingGuideValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto& owner = navigation::planPeer(handle);
        if (!owner.value)
            return optional(*env, nullptr);
        return following::guide(*env, owner.value->configuration(), owner.value->prepared(), 0);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_plan_NativePlan_admitValue(
    JNIEnv* env, jclass, jlong handle, jobject revision) {
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::planPeer(handle);
        owner.begin();
        const auto before = owner.work.used();
        rgn::NavigationAdmission result{rgn::NavigationAdmissionStatus::refused, {}};
        if (owner.execution)
            result.status = rgn::NavigationAdmissionStatus::authorityUnresolved;
        else {
            const auto identity = movement::readRevision(*env, revision);
            if (!identity.identity || !identity.revision)
                result.problem.issue = rgn::NavigationIssue::invalidInput;
            else {
                bool transferred{};
                if (owner.value)
                    transferred = owner.value->execution(owner.execution, identity);
                else if (owner.direct && owner.direct->sequence) {
                    auto& prepared = *owner.direct;
                    owner.execution.emplace(std::move(prepared.sequence),
                                            owner.world->value(),
                                            prepared.queries.get(),
                                            prepared.settings,
                                            prepared.checks,
                                            identity,
                                            owner.work,
                                            owner.memory);
                    transferred = true;
                }
                const auto report =
                    owner.value ? std::optional{owner.value->report()} : std::nullopt;
                result.status = transferred ? rgn::NavigationAdmissionStatus::ready
                                : !report || report->phase == rgn::NavigationPhase::ready
                                    ? rgn::NavigationAdmissionStatus::refused
                                    : rgn::NavigationAdmissionStatus::notReady;
                if (report)
                    result.problem = report->problem;
                // The slot is authoritative even if a future native refusal
                // happens after transfer. No grant/control is created here.
                result.committed = owner.execution.has_value();
            }
        }
        return execution::admission(
            *env, execution::view(owner.execution), result, owner.work.used() - before, 0);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_plan_NativePlan_followValue(JNIEnv* env,
                                                             jclass,
                                                             jlong handle,
                                                             jobject registry,
                                                             jobject revision,
                                                             jobject input,
                                                             jobject limits) {
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::planPeer(handle);
        owner.begin();
        auto state = registry
                         ? readPeer<steering::RegistryPeer>(
                               *env, registry, "rgn/internal/jni/motion/steering/NativeRegistry")
                               .state
                         : nullptr;
        Record bounded(*env, limits), values(*env, input);
        rgn::WorkBudget preparation(navigation::size(bounded.wide("work")));
        rgn::QuotaResource memory(navigation::size(bounded.wide("maximumInputBytes")),
                                  *std::pmr::new_delete_resource());
        rgn::NavigationAdmission result{rgn::NavigationAdmissionStatus::refused, {}};
        if (!owner.value) {
            result.problem = {rgn::NavigationIssue::unsupported};
            result.problem.movement = rgn::MovementStatus::unsupported;
            return following::report(*env, execution::view(owner.execution), result, 0, 0, 0);
        }
        const auto fail = [&](rgn::NavigationIssue issue, rgn::MovementStatus detail) {
            result.problem.issue = issue;
            result.problem.movement = detail;
        };
        try {
            auto captured = following::readInput(*env,
                                                 owner.value->configuration(),
                                                 owner.value->prepared(),
                                                 state,
                                                 values,
                                                 bounded,
                                                 preparation,
                                                 memory,
                                                 owner.memory);
            result = owner.value->follow(owner.execution,
                                         movement::readRevision(*env, revision),
                                         captured.view(),
                                         preparation);
        } catch (const navigation::detail::PermissionRefusal& error) {
            fail(error.issue, error.detail);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            fail(rgn::NavigationIssue::memoryLimit, rgn::MovementStatus::memoryLimit);
        } catch (const std::bad_alloc&) {
            fail(rgn::NavigationIssue::allocationFailure, rgn::MovementStatus::allocationFailure);
        }
        // Preparation is borrowed by follow only. The nonmovable slot retains
        // the ORIGINAL plan grant/PMR, including post-commit publication failure.
        return following::report(
            *env, execution::view(owner.execution), result, preparation.used(), memory.peak(), 0);
    });
}

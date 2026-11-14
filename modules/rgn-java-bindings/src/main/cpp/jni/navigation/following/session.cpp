// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "detail/input.h"
#include "values.h"
#include "../session/session.h"
#include "../../movement/values.h"
#include "rgn_internal_jni_navigation_session_NativeSession.h"

using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
namespace following = rgn_java::jni::navigation::following;
namespace steering = rgn_java::jni::steering;
namespace movement = rgn_java::jni::movement;
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_session_NativeSession_followingGuideValue(JNIEnv* env,
                                                                           jclass,
                                                                           jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto& owner = navigation::sessionPeer(handle);
        return following::guide(*env,
                                owner.value->configuration(),
                                owner.value->prepared(),
                                owner.value->report().search.episode);
    });
}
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
        auto state = registry
                         ? readPeer<steering::RegistryPeer>(
                               *env, registry, "rgn/internal/jni/motion/steering/NativeRegistry")
                               .state
                         : nullptr;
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
                auto input = following::readInput(*env,
                                                  owner.value->configuration(),
                                                  owner.value->prepared(),
                                                  state,
                                                  values,
                                                  bounded,
                                                  *work,
                                                  memory,
                                                  owner.memory,
                                                  owner.value->report().search.episode);
                result = owner.value->follow(
                    movement::readRevision(*env, execution), input.view(), *work);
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
        return following::report(
            *env, owner.executionView(), result, used, memory.peak(), sizeof(rgn::WorkBudget));
    });
}

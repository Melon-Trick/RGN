// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "session.h"
#include "../execution/values.h"
#include "../../movement/values.h"
#include "rgn_internal_jni_navigation_session_NativeSession.h"

using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
namespace execution = rgn_java::jni::navigation::execution;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_admitValue(
    JNIEnv* env, jclass, jlong handle, jobject revision, jobject limits) {
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::sessionPeer(handle);
        owner.begin();
        Record bounded(*env, limits);
        if (navigation::size(bounded.wide("maximumControlBytes")) < sizeof(rgn::WorkBudget))
            return execution::admission(
                *env,
                owner.executionView(),
                {rgn::NavigationAdmissionStatus::refused, {rgn::NavigationIssue::memoryLimit}},
                0,
                sizeof(rgn::WorkBudget));
        const auto identity = movement::readRevision(*env, revision);
        if (!identity.identity || !identity.revision)
            return execution::admission(
                *env,
                owner.executionView(),
                {rgn::NavigationAdmissionStatus::refused, {rgn::NavigationIssue::invalidInput}},
                0,
                sizeof(rgn::WorkBudget));
        auto work = std::make_unique<rgn::WorkBudget>(navigation::size(bounded.wide("work")));
        if (!work->consume(navigation::size(bounded.wide("consumed"))))
            return execution::admission(
                *env,
                owner.executionView(),
                {rgn::NavigationAdmissionStatus::refused, {rgn::NavigationIssue::workLimit}},
                work->used(),
                sizeof(rgn::WorkBudget));
        const auto result = owner.value->admit(identity, *work);
        const auto used = work->used();
        // Grant adoption is based on native commit, never the eventual report or
        // Java publication. The same execution owner can outlive planning repair.
        if (result.committed)
            owner.executionWork = std::move(work);
        owner.settled();
        return execution::admission(
            *env, owner.executionView(), result, used, sizeof(rgn::WorkBudget));
    });
}

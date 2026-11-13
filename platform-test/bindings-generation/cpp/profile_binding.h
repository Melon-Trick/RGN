// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "profile_probe.h"
#include <jni.h>
#include <memory_resource>
#include <vector>
namespace rgn_probe {
// Private typed access to one peer, never a process-wide root registry.
struct ProfileAccess {
    static rgn::NavigationProfileBuilder* builder(jlong) noexcept;
    static rgn::NavigationProfileBuilder::Routing* routing(jlong);
    static void routing(jlong, rgn::NavigationProfileBuilder::Routing);
    static void checkBuilder(jlong, rgn::NavigationProfileBuilder*);
    static rgn::WorkBudget* work(jlong) noexcept;
    static std::pmr::memory_resource* memory(jlong) noexcept;
    static std::pmr::vector<char> text(JNIEnv&, jlong, jstring);
    static jobject publish(JNIEnv&, jlong, rgn::NavigationProfileBuild);
    static jobject publish(JNIEnv&, ProfileResult);
};
}

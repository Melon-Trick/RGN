// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "factory.h"
#include "../values.h"
#include "rgn_internal_jni_navigation_search_NativeRegistries.h"

using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_search_NativeRegistries_integratedValue(
    JNIEnv* env, jclass, jlong maximumHandleBytes) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        const bool admitted =
            navigation::size(maximumHandleBytes) >= sizeof(navigation::RegistryPeer);
        const auto finish = [&](jobject owner) {
            return construct(
                *env,
                "rgn/internal/jni/navigation/search/NativeRegistries$Build",
                "(Lrgn/support/Status;JJJJLjava/util/Optional;)V",
                status(*env, admitted ? "READY" : "MEMORY_LIMIT"),
                static_cast<jlong>(sizeof(navigation::RegistryPeer)),
                static_cast<jlong>(sizeof(rgn::SearchRegistry)
                                   + sizeof(rgn::IncrementalSearchRegistry)),
                jlong{0},
                static_cast<jlong>(sizeof(jlong) + sizeof(navigation::factory::RegistryBuild)),
                optional(*env, owner));
        };
        if (!admitted)
            return finish(nullptr);
        auto peer = std::make_unique<navigation::RegistryPeer>(
            navigation::RegistryPeer{std::make_shared<const rgn::SearchRegistry>(),
                                     std::make_shared<const rgn::IncrementalSearchRegistry>(),
                                     {}});
        return publishPeer(*env, std::move(peer), [&](jlong address) {
            return finish(construct(
                *env, "rgn/internal/jni/navigation/search/NativeRegistries", "(J)V", address));
        });
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_navigation_search_NativeRegistries_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<bool>(*env, [&] {
        delete reinterpret_cast<navigation::RegistryPeer*>(static_cast<std::uintptr_t>(handle));
        return true;
    });
}

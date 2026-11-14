// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "registry.h"
#include "../../support/text.h"
#include "../../navigation/values.h"
#include "rgn_internal_jni_motion_smoothing_NativeSmoothingRegistry.h"
#include <rgn/support/quota_resource.h>

namespace rgn_java::jni::smoothing {
namespace {
RegistryPeer& peer(jlong handle) {
    return *reinterpret_cast<RegistryPeer*>(static_cast<std::uintptr_t>(handle));
}
jobject
report(JNIEnv& env, const char* result, const RegistryPeer* owner, std::size_t conversion = 0) {
    return construct(env,
                     "rgn/internal/jni/motion/smoothing/NativeSmoothingRegistry$Report",
                     "(Lrgn/support/Status;JJJJJJ)V",
                     status(env, result),
                     static_cast<jlong>(owner ? owner->strategies : 0),
                     static_cast<jlong>(owner ? owner->keys : 0),
                     static_cast<jlong>(owner ? owner->bytes : 0),
                     static_cast<jlong>(owner ? owner->work.used() : 0),
                     static_cast<jlong>(conversion),
                     static_cast<jlong>(sizeof(RegistryPeer)));
}
}
}
using namespace rgn_java::jni;
namespace smoothing = rgn_java::jni::smoothing;
JNIEXPORT jlong JNICALL
Java_rgn_internal_jni_motion_smoothing_NativeSmoothingRegistry_controlBytesValue(JNIEnv*, jclass) {
    return sizeof(smoothing::RegistryPeer);
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_smoothing_NativeSmoothingRegistry_createValue(
    JNIEnv* env, jclass, jobject limits, jlong maximumHandleBytes) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        const auto finish = [&](jobject owner,
                                const smoothing::RegistryPeer* peer,
                                const char* result) {
            return construct(
                *env,
                "rgn/internal/jni/motion/smoothing/NativeSmoothingRegistry$Build",
                "(Lrgn/internal/jni/motion/smoothing/NativeSmoothingRegistry$Report;Ljava/util/Optional;)V",
                smoothing::report(*env, result, peer),
                optional(*env, owner));
        };
        if (navigation::size(maximumHandleBytes) < sizeof(smoothing::RegistryPeer))
            return finish(nullptr, nullptr, "MEMORY_LIMIT");
        Record input(*env, limits);
        auto owner = std::make_unique<smoothing::RegistryPeer>(
            navigation::size(input.wide("maximumStrategies")),
            navigation::size(input.wide("maximumKeyBytes")),
            navigation::size(input.wide("maximumBytes")),
            navigation::size(input.wide("maximumWireBytes")),
            navigation::size(input.wide("work")));
        if (!owner->work.consume(1))
            return finish(nullptr, owner.get(), "WORK_LIMIT");
        auto* facts = owner.get();
        return publishPeer(*env, std::move(owner), [&](jlong address) {
            return finish(construct(*env,
                                    "rgn/internal/jni/motion/smoothing/NativeSmoothingRegistry",
                                    "(J)V",
                                    address),
                          facts,
                          "READY");
        });
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_smoothing_NativeSmoothingRegistry_addValue(
    JNIEnv* env, jclass, jlong handle, jstring key, jobject strategy) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        auto& owner = smoothing::peer(handle);
        constexpr auto recordBytes = sizeof(std::string) + sizeof(rgn::SmoothingFunction) + 1;
        const auto fixedBytes = recordBytes + smoothing::callbackBytes();
        if (owner.strategies >= owner.maximumStrategies
            || fixedBytes > owner.maximumBytes - owner.bytes)
            return smoothing::report(*env, "MEMORY_LIMIT", &owner);
        rgn::QuotaResource memory(owner.maximumConversion, *std::pmr::new_delete_resource());
        const char* failure = "READY";
        try {
            auto bytes = readText(*env, key, owner.maximumKeys - owner.keys, &owner.work, memory);
            if (bytes.empty())
                return smoothing::report(*env, "INVALID", &owner, memory.peak());
            if (bytes.size() > owner.maximumBytes - owner.bytes - fixedBytes)
                return smoothing::report(*env, "MEMORY_LIMIT", &owner, memory.peak());
            // N custom/R builtins, K key bytes: O(K log(N+R)) lookup/insertion,
            // O(K) transient bytes and O(N+sum(K)) logical retained payload.
            // Dispatch owns three references per entry. Tree/allocator/VM/host
            // payload costs excluded; N/K and the conversion cap bound growth.
            auto function = smoothing::callback(*env, strategy);
            if (!owner.value.add(std::string(bytes.data(), bytes.size()), std::move(function)))
                return smoothing::report(*env, "INVALID", &owner, memory.peak());
            ++owner.strategies;
            owner.keys += bytes.size();
            owner.bytes += fixedBytes + bytes.size();
        } catch (const TextError& error) {
            failure = error.failure == TextFailure::workLimit     ? "WORK_LIMIT"
                      : error.failure == TextFailure::memoryLimit ? "MEMORY_LIMIT"
                                                                  : "INVALID";
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            failure = "MEMORY_LIMIT";
        } catch (const std::bad_alloc&) {
            failure = "ALLOCATION_FAILURE";
        }
        return smoothing::report(*env, failure, &owner, memory.peak());
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_smoothing_NativeSmoothingRegistry_inspectValue(JNIEnv* env,
                                                                            jclass,
                                                                            jlong handle) {
    return invoke<jobject>(
        *env, [&] { return smoothing::report(*env, "READY", &smoothing::peer(handle)); });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_motion_smoothing_NativeSmoothingRegistry_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<bool>(*env, [&] {
        delete &smoothing::peer(handle);
        return true;
    });
}

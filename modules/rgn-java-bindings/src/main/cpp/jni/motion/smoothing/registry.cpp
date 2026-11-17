// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "registry.h"
#include "../../../motion/smoothing/registry_wire.h"
#include "../../support/text.h"
#include "../../navigation/values.h"
#include "rgn_internal_jni_motion_smoothing_NativeSmoothingRegistry.h"
#include <rgn/support/quota_resource.h>

namespace rgn_java::jni::smoothing {
namespace {
class SetupWire {
public:
    explicit SetupWire(std::size_t cap) noexcept : cap_(cap) {}
    bool visit(std::size_t bytes) noexcept {
        if (bytes > remaining())
            return false;
        used_ += bytes;
        return true;
    }
    std::size_t remaining() const noexcept {
        return cap_ - used_;
    }
    std::size_t used() const noexcept {
        return used_;
    }

private:
    const std::size_t cap_;
    std::size_t used_{};
};
RegistryPeer& peer(jlong handle) {
    return *reinterpret_cast<RegistryPeer*>(static_cast<std::uintptr_t>(handle));
}
jobject report(JNIEnv& env, const char* result, const RegistryPeer* owner, std::size_t wire) {
    return construct(env,
                     "rgn/internal/jni/motion/smoothing/NativeSmoothingRegistry$Report",
                     "(Lrgn/support/Status;JJJJJJ)V",
                     status(env, result),
                     static_cast<jlong>(owner ? owner->strategies : 0),
                     static_cast<jlong>(owner ? owner->keys : 0),
                     static_cast<jlong>(owner ? owner->bytes : 0),
                     static_cast<jlong>(owner ? owner->work.used() : 0),
                     static_cast<jlong>(wire),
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
    return invokeValue<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        Record input(*env, limits);
        const auto maximumWire = navigation::size(input.wide("maximumWireBytes"));
        smoothing::SetupWire wire(maximumWire);
        const auto finish = [&](jobject owner,
                                const smoothing::RegistryPeer* peer,
                                const char* result) {
            return construct(
                *env,
                "rgn/internal/jni/motion/smoothing/NativeSmoothingRegistry$Build",
                "(Lrgn/internal/jni/motion/smoothing/NativeSmoothingRegistry$Report;Ljava/util/Optional;)V",
                smoothing::report(*env, result, peer, wire.used()),
                optional(*env, owner));
        };
        if (navigation::size(maximumHandleBytes) < sizeof(smoothing::RegistryPeer))
            return finish(nullptr, nullptr, "MEMORY_LIMIT");
        // O(1) admission preserves the public setup prefix without allocating wire.
        const auto& layout = rgn_java::smoothing::registryWireLayout;
        if (!wire.visit(layout.input) || !wire.visit(layout.report) || !wire.visit(layout.owner))
            return finish(nullptr, nullptr, "MEMORY_LIMIT");
        if (rgn_java::support::OwnerCallGuard::busy())
            return finish(nullptr, nullptr, "REENTRANT");
        const auto credits = static_cast<std::uint64_t>(input.wide("work"));
        if (!credits)
            return finish(nullptr, nullptr, "WORK_LIMIT");
        return invoke<jobject>(*env, [&] {
            std::unique_ptr<smoothing::RegistryPeer> owner;
            try {
                owner = std::make_unique<smoothing::RegistryPeer>(
                    navigation::size(input.wide("maximumStrategies")),
                    navigation::size(input.wide("maximumKeyBytes")),
                    navigation::size(input.wide("maximumBytes")),
                    maximumWire,
                    credits);
            } catch (const std::bad_alloc&) {
                return finish(nullptr, nullptr, "ALLOCATION_FAILURE");
            }
            (void)owner->work.consume(1);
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
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_smoothing_NativeSmoothingRegistry_addValue(
    JNIEnv* env, jclass, jlong handle, jstring key, jobject strategy) {
    return invokeValue<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        auto& owner = smoothing::peer(handle);
        constexpr auto recordBytes = sizeof(std::string) + sizeof(rgn::SmoothingFunction) + 1;
        smoothing::SetupWire wire(owner.maximumWire);
        const auto finish = [&](const char* result) {
            return smoothing::report(*env, result, &owner, wire.used());
        };
        const auto& layout = rgn_java::smoothing::registryWireLayout;
        if (!wire.visit(layout.report) || !wire.visit(layout.key))
            return finish("MEMORY_LIMIT");
        rgn::QuotaResource memory(wire.remaining(), *std::pmr::new_delete_resource());
        try {
            auto bytes = readText(*env, key, wire.remaining(), nullptr, memory);
            if (bytes.empty())
                return finish("INVALID");
            const auto count = bytes.size();
            (void)wire.visit(count);
            if (rgn_java::support::OwnerCallGuard::busy())
                return finish("REENTRANT");
            const auto remaining = owner.maximumBytes - owner.bytes;
            if (owner.strategies >= owner.maximumStrategies
                || count > owner.maximumKeys - owner.keys || recordBytes > remaining
                || count > remaining - recordBytes)
                return finish("MEMORY_LIMIT");
            if (!owner.work.consume(1) || !owner.work.consume(count))
                return finish("WORK_LIMIT");
            return invoke<jobject>(*env, [&] {
                // N custom/R builtins, K key bytes: O(K log(N+R)) lookup and insertion,
                // O(K) transient bytes and O(N+sum(K)) logical retained payload.
                // Dispatch/VM/tree costs are separate, with one dispatch per accepted entry.
                try {
                    auto function =
                        smoothing::callback(*env, strategy, owner.callbackFailure, true);
                    if (!owner.value.add(std::string(bytes.data(), count), std::move(function)))
                        return finish("INVALID");
                    ++owner.strategies;
                    owner.keys += count;
                    owner.bytes += recordBytes + count;
                } catch (const std::bad_alloc&) {
                    return finish("ALLOCATION_FAILURE");
                }
                return finish("READY");
            });
        } catch (const TextError& error) {
            return finish(error.failure == TextFailure::memoryLimit ? "MEMORY_LIMIT" : "INVALID");
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return finish("MEMORY_LIMIT");
        } catch (const std::bad_alloc&) {
            return finish("ALLOCATION_FAILURE");
        }
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_smoothing_NativeSmoothingRegistry_inspectValue(JNIEnv* env,
                                                                            jclass,
                                                                            jlong handle) {
    return invokeValue<jobject>(*env, [&] {
        const auto* result = rgn_java::support::OwnerCallGuard::busy() ? "REENTRANT" : "READY";
        return smoothing::report(
            *env, result, &smoothing::peer(handle), rgn_java::smoothing::registryWireLayout.report);
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_motion_smoothing_NativeSmoothingRegistry_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<bool>(*env, [&] {
        delete &smoothing::peer(handle);
        return true;
    });
}

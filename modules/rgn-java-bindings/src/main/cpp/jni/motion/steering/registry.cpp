// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "registry.h"
#include "controls.h"
#include "registry_controls.h"
#include "../../support/text.h"
#include "../../navigation/values.h"
#include "rgn_internal_jni_motion_steering_NativeRegistry.h"
#include <rgn/support/quota_resource.h>
#include <array>

namespace rgn_java::jni::steering {
std::size_t registryEntryBytes() noexcept {
    return sizeof(std::string) + sizeof(rgn::SteeringFunction) + sizeof(rgn::SteeringValidation)
           + callbackControlBytes() + 1;
}
namespace {
RegistryPeer& peer(jlong handle) {
    return *reinterpret_cast<RegistryPeer*>(static_cast<std::uintptr_t>(handle));
}
using Kind = rgn::SteeringStatus;
jobject report(JNIEnv& env,
               Kind kind,
               const RegistryState* owner,
               std::size_t conversion = 0,
               bool created = false) {
    return construct(env,
                     "rgn/internal/jni/motion/steering/NativeRegistry$Report",
                     "(Lrgn/support/Status;JJJJJJJ)V",
                     status(env, statusName(kind)),
                     static_cast<jlong>(owner ? owner->entries : 0),
                     static_cast<jlong>(owner ? owner->keys : 0),
                     static_cast<jlong>(owner ? owner->bytes : 0),
                     static_cast<jlong>(owner ? owner->work.used() : 0),
                     static_cast<jlong>(conversion),
                     static_cast<jlong>(sizeof(RegistryPeer)),
                     static_cast<jlong>(created ? sizeof(RegistryState) : 0));
}
jobject
build(JNIEnv& env, Kind kind, std::unique_ptr<RegistryPeer> value = {}, bool created = false) {
    const auto facts = report(env, kind, value ? value->state.get() : nullptr, 0, created);
    const auto finish = [&](jobject owner) {
        return construct(
            env,
            "rgn/internal/jni/motion/steering/NativeRegistry$Build",
            "(Lrgn/internal/jni/motion/steering/NativeRegistry$Report;Ljava/util/Optional;)V",
            facts,
            optional(env, owner));
    };
    if (kind != Kind::ready)
        return finish(nullptr);
    return publishPeer(env, std::move(value), [&](jlong address) {
        return finish(
            construct(env, "rgn/internal/jni/motion/steering/NativeRegistry", "(J)V", address));
    });
}
rgn::SteeringAxis axis(JNIEnv& env, jobject value) {
    constexpr std::array names{"LINEAR", "RADIAL", "TANGENTIAL", "ANGULAR", "NORMAL", "DRIVE"};
    for (std::size_t i = 0; i < names.size(); ++i)
        if (enumMatches(env,
                        value,
                        "rgn/motion/steering/SteeringRegistry$Axis",
                        names[i],
                        "Lrgn/motion/steering/SteeringRegistry$Axis;"))
            return static_cast<rgn::SteeringAxis>(i);
    throw Refusal{Kind::invalidInput};
}
}
}
using namespace rgn_java::jni;
namespace steering = rgn_java::jni::steering;
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_steering_NativeRegistry_controlsValue(JNIEnv* env, jclass) {
    return invokeValue<jobject>(*env, [&] {
        // Three public setup scalars, independent of a C ABI or JVM object layout.
        // O(1) metadata, excluding native owner construction and VM allocation.
        return generated::copyValue(
            *env,
            steering::RegistryControls{sizeof(steering::RegistryPeer)
                                           + sizeof(steering::RegistryState),
                                       steering::registryEntryBytes(),
                                       2 * sizeof(std::size_t) + sizeof(std::uint64_t)});
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_NativeRegistry_createValue(
    JNIEnv* env, jclass, jobject limits) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        Record v(*env, limits);
        if (steering::amount(v.wide("maximumHandleBytes"))
            < sizeof(steering::RegistryPeer) + sizeof(steering::RegistryState))
            return steering::build(*env, rgn::SteeringStatus::memoryLimit, {}, true);
        auto state =
            std::make_shared<steering::RegistryState>(steering::amount(v.wide("maximumStrategies")),
                                                      steering::amount(v.wide("maximumKeyBytes")),
                                                      steering::amount(v.wide("maximumBytes")),
                                                      steering::amount(v.wide("conversionBytes")),
                                                      steering::amount(v.wide("callbackBytes")),
                                                      steering::amount(v.wide("work")));
        auto peer =
            std::make_unique<steering::RegistryPeer>(steering::RegistryPeer{std::move(state)});
        const auto result = peer->state->work.consume(1) ? rgn::SteeringStatus::ready
                                                         : rgn::SteeringStatus::workLimit;
        return steering::build(*env, result, std::move(peer), true);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_NativeRegistry_shareValue(
    JNIEnv* env, jclass, jlong handle, jlong cap) {
    return invoke<jobject>(*env, [&] {
        if (steering::amount(cap) < sizeof(steering::RegistryPeer))
            return steering::build(*env, rgn::SteeringStatus::memoryLimit);
        // O(1) shared setup/control capture, no map/closure/host payload copy.
        return steering::build(*env,
                               rgn::SteeringStatus::ready,
                               std::make_unique<steering::RegistryPeer>(steering::peer(handle)));
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_steering_NativeRegistry_addValue(JNIEnv* env,
                                                              jclass,
                                                              jlong handle,
                                                              jstring key,
                                                              jobject axis,
                                                              jobject algorithm,
                                                              jobject validator) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        auto& owner = *steering::peer(handle).state;
        const auto fixed = steering::registryEntryBytes();
        if (owner.entries >= owner.maximumEntries || fixed > owner.maximumBytes - owner.bytes)
            return steering::report(*env, rgn::SteeringStatus::memoryLimit, &owner);
        rgn::QuotaResource memory(owner.maximumConversion, *std::pmr::new_delete_resource());
        auto result = rgn::SteeringStatus::ready;
        try {
            const auto selected = steering::axis(*env, axis);
            auto bytes = readText(*env, key, owner.maximumKeys - owner.keys, &owner.work, memory);
            if (bytes.empty())
                result = rgn::SteeringStatus::invalidInput;
            else if (bytes.size() > owner.maximumBytes - owner.bytes - fixed)
                result = rgn::SteeringStatus::memoryLimit;
            else {
                // N entries/K key bytes: O(K log(N+R)) comparisons/copy, O(K)
                // conversion, O(N+sum(K)) logical retained payload. R builtins,
                // tree/allocator metadata and VM/host payloads are separate.
                auto functions =
                    steering::callbacks(*env, algorithm, validator, owner.maximumCallback);
                if (!owner.value.add(std::string(bytes.data(), bytes.size()),
                                     std::move(functions.calculate),
                                     std::move(functions.validate),
                                     selected))
                    result = rgn::SteeringStatus::invalidInput;
                else {
                    ++owner.entries;
                    owner.keys += bytes.size();
                    owner.bytes += fixed + bytes.size();
                }
            }
        } catch (const TextError& error) {
            result = error.failure == TextFailure::workLimit ? rgn::SteeringStatus::workLimit
                     : error.failure == TextFailure::memoryLimit
                         ? rgn::SteeringStatus::memoryLimit
                         : rgn::SteeringStatus::invalidInput;
        } catch (const steering::Refusal& error) {
            result = error.status;
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            result = rgn::SteeringStatus::memoryLimit;
        } catch (const std::bad_alloc&) {
            result = rgn::SteeringStatus::allocationFailure;
        }
        return steering::report(*env, result, &owner, memory.peak());
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_NativeRegistry_inspectValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        return steering::report(
            *env, rgn::SteeringStatus::ready, steering::peer(handle).state.get());
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_motion_steering_NativeRegistry_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<bool>(*env, [&] {
        delete &steering::peer(handle);
        return true;
    });
}

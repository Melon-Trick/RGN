// Generated from C++ values; do not edit.
#pragma once
#include "jni/support/generated_values.h"
#include "jni/navigation/profile/metadata.h"
#include "jni/navigation/profile/values.h"
#include "jni/movement/values.h"
namespace rgn_java::jni::generated {
template <>
struct Codec<rgn::NavigationRepairProvenance> {
    static jobject copy(JNIEnv& env, const rgn::NavigationRepairProvenance& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = profile::origin(env, value.origin);
        auto field1 = movement::revision(env, value.revision);
        return frame.pop(construct(
            env,
            "rgn/navigation/profile/NavigationProfile$RepairChoice",
            "(Lrgn/navigation/configuration/NavigationRequest$Origin;Lrgn/support/Revision;)V",
            field0,
            field1));
    }
};
template <>
struct Codec<rgn_java::jni::profile::Metadata> {
    static jobject copy(JNIEnv& env, const rgn_java::jni::profile::Metadata& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = static_cast<jboolean>(value.ground);
        auto field1 = static_cast<jboolean>(value.volume);
        auto field2 = copyValue(env, value.repair);
        return frame.pop(construct(env,
                                   "rgn/internal/jni/navigation/profile/ProfileMetadata",
                                   "(ZZLjava/util/Optional;)V",
                                   field0,
                                   field1,
                                   field2));
    }
};
}

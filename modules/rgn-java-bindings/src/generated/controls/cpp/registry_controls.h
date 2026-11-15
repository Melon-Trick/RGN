// Generated from C++ controls; do not edit.
#pragma once
#include "jni/support/generated_values.h"
#include "jni/motion/steering/controls.h"
namespace rgn_java::jni::generated {
template <>
struct Codec<rgn_java::jni::steering::RegistryControls> {
    static jobject copy(JNIEnv& env, const rgn_java::jni::steering::RegistryControls& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.peerBytes);
        auto field1 = countValue(value.entryBytes);
        auto field2 = countValue(value.setupBytes);
        return frame.pop(construct(env,
                                   "rgn/internal/jni/motion/steering/RegistryControls",
                                   "(JJJ)V",
                                   field0,
                                   field1,
                                   field2));
    }
};
}

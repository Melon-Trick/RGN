// Generated from C++ controls; do not edit.
#pragma once
#include "jni/support/generated_values.h"
#include "jni/movement/controls.h"
namespace rgn_java::jni::generated {
template <>
struct Codec<rgn_java::jni::movement::Controls> {
    static jobject copy(JNIEnv& env, const rgn_java::jni::movement::Controls& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.peerBytes);
        auto field1 = countValue(value.sampledBytes);
        auto field2 = countValue(value.stepBytes);
        return frame.pop(construct(
            env, "rgn/internal/jni/movement/ModelControls", "(JJJ)V", field0, field1, field2));
    }
};
}

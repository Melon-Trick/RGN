// Generated from C++ controls; do not edit.
#pragma once
#include "jni/support/generated_values.h"
#include "jni/movement/controls.h"
namespace rgn_java::jni::generated {
template <>
struct Codec<rgn_java::jni::movement::DeclaredControls> {
    static jobject copy(JNIEnv& env, const rgn_java::jni::movement::DeclaredControls& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.cubicBytes);
        auto field1 = countValue(value.sampledBytes);
        auto field2 = countValue(value.stepBytes);
        auto field3 = countValue(value.phaseBytes);
        return frame.pop(construct(env,
                                   "rgn/internal/jni/movement/DeclaredControls",
                                   "(JJJJ)V",
                                   field0,
                                   field1,
                                   field2,
                                   field3));
    }
};
}

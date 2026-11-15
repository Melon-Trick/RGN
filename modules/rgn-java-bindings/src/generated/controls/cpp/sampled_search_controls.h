// Generated from C++ controls; do not edit.
#pragma once
#include "jni/support/generated_values.h"
#include "jni/movement/controls.h"
namespace rgn_java::jni::generated {
template <>
struct Codec<rgn_java::jni::movement::SampledSearchControls> {
    static jobject copy(JNIEnv& env, const rgn_java::jni::movement::SampledSearchControls& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.nodeBytes);
        auto field1 = countValue(value.edgeBytes);
        auto field2 = countValue(value.modelBytes);
        auto field3 = countValue(value.stepBytes);
        return frame.pop(construct(env,
                                   "rgn/internal/jni/movement/SampledSearchControls",
                                   "(JJJJ)V",
                                   field0,
                                   field1,
                                   field2,
                                   field3));
    }
};
}

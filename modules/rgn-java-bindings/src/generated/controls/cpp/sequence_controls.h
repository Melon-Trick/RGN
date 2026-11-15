// Generated from C++ controls; do not edit.
#pragma once
#include "jni/support/generated_values.h"
#include "jni/movement/controls.h"
namespace rgn_java::jni::generated {
template <>
struct Codec<rgn_java::jni::movement::SequenceControls> {
    static jobject copy(JNIEnv& env, const rgn_java::jni::movement::SequenceControls& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.inputBytes);
        auto field1 = countValue(value.phaseBytes);
        auto field2 = countValue(value.callbackBytes);
        auto field3 = countValue(value.planBytes);
        auto field4 = countValue(value.endpointBytes);
        return frame.pop(construct(env,
                                   "rgn/internal/jni/movement/SequenceControls",
                                   "(JJJJJ)V",
                                   field0,
                                   field1,
                                   field2,
                                   field3,
                                   field4));
    }
};
}

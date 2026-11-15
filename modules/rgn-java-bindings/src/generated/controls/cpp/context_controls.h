// Generated from C++ controls; do not edit.
#pragma once
#include "jni/support/generated_values.h"
#include "jni/navigation/context/controls.h"
namespace rgn_java::jni::generated {
template <>
struct Codec<rgn_java::jni::navigation::ContextControls> {
    static jobject copy(JNIEnv& env, const rgn_java::jni::navigation::ContextControls& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.peerBytes);
        auto field1 = countValue(value.groundBytes);
        auto field2 = countValue(value.volumeBytes);
        auto field3 = countValue(value.sourceBytes);
        auto field4 = countValue(value.compositionBytes);
        auto field5 = countValue(value.variantBytes);
        auto field6 = countValue(value.portBytes);
        auto field7 = countValue(value.transferBytes);
        auto field8 = countValue(value.keyBytes);
        auto field9 = countValue(value.stateBytes);
        return frame.pop(construct(env,
                                   "rgn/internal/jni/navigation/context/ContextControls",
                                   "(JJJJJJJJJJ)V",
                                   field0,
                                   field1,
                                   field2,
                                   field3,
                                   field4,
                                   field5,
                                   field6,
                                   field7,
                                   field8,
                                   field9));
    }
};
}

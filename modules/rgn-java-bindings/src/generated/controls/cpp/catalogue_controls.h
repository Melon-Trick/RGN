// Generated from C++ controls; do not edit.
#pragma once
#include "jni/support/generated_values.h"
#include "jni/movement/catalogue/controls.h"
namespace rgn_java::jni::generated {
template <>
struct Codec<rgn_java::jni::movement::catalogue::Controls> {
    static jobject copy(JNIEnv& env, const rgn_java::jni::movement::catalogue::Controls& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.peerBytes);
        auto field1 = countValue(value.readBytes);
        auto field2 = countValue(value.modelBytes);
        auto field3 = countValue(value.durationBytes);
        return frame.pop(construct(env,
                                   "rgn/internal/jni/movement/catalogue/CatalogueControls",
                                   "(JJJJ)V",
                                   field0,
                                   field1,
                                   field2,
                                   field3));
    }
};
}

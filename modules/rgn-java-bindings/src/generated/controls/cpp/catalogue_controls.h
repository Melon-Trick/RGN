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
        auto field1 = countValue(value.buildBytes);
        auto field2 = countValue(value.reportBytes);
        auto field3 = countValue(value.shareBytes);
        auto field4 = countValue(value.selectionBytes);
        auto field5 = countValue(value.selectionKeyBytes);
        auto field6 = countValue(value.selectionPatchBytes);
        auto field7 = countValue(value.readBytes);
        auto field8 = countValue(value.modelBytes);
        auto field9 = countValue(value.durationBytes);
        return frame.pop(construct(env,
                                   "rgn/internal/jni/movement/catalogue/CatalogueControls",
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

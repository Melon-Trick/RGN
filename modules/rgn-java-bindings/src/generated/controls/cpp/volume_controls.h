// Generated from C++ controls; do not edit.
#pragma once
#include "jni/support/generated_values.h"
#include "jni/geometry/volume/controls.h"
namespace rgn_java::jni::generated {
template <>
struct Codec<rgn_java::jni::volume::Controls> {
    static jobject copy(JNIEnv& env, const rgn_java::jni::volume::Controls& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.peerBytes);
        auto field1 = countValue(value.externalBytes);
        auto field2 = countValue(value.buildBytes);
        auto field3 = countValue(value.attachBytes);
        auto field4 = countValue(value.infoBytes);
        auto field5 = countValue(value.locateBytes);
        auto field6 = countValue(value.cellQueryBytes);
        auto field7 = countValue(value.classifyBytes);
        auto field8 = countValue(value.visitBytes);
        auto field9 = countValue(value.callbackLocateBytes);
        auto field10 = countValue(value.callbackCellBytes);
        auto field11 = countValue(value.callbackClassifyBytes);
        auto field12 = countValue(value.callbackVisitBytes);
        auto field13 = countValue(value.cellBytes);
        return frame.pop(construct(env,
                                   "rgn/internal/jni/geometry/volume/VolumeControls",
                                   "(JJJJJJJJJJJJJJ)V",
                                   field0,
                                   field1,
                                   field2,
                                   field3,
                                   field4,
                                   field5,
                                   field6,
                                   field7,
                                   field8,
                                   field9,
                                   field10,
                                   field11,
                                   field12,
                                   field13));
    }
};
}

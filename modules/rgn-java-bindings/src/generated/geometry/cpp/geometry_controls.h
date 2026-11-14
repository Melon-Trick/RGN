// Generated from C++ controls; do not edit.
#pragma once
#include "jni/support/generated_values.h"
#include "jni/geometry/ground/controls.h"
namespace rgn_java::jni::generated {
template <>
struct Codec<rgn_java::jni::ground::Controls> {
    static jobject copy(JNIEnv& env, const rgn_java::jni::ground::Controls& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.peerBytes);
        auto field1 = countValue(value.buildBytes);
        auto field2 = countValue(value.importBytes);
        auto field3 = countValue(value.infoBytes);
        auto field4 = countValue(value.pageBytes);
        auto field5 = countValue(value.triangleBytes);
        auto field6 = countValue(value.vertexBytes);
        auto field7 = countValue(value.polygonBytes);
        auto field8 = countValue(value.cornerBytes);
        return frame.pop(construct(env,
                                   "rgn/internal/jni/geometry/ground/GroundControls",
                                   "(JJJJJJJJJ)V",
                                   field0,
                                   field1,
                                   field2,
                                   field3,
                                   field4,
                                   field5,
                                   field6,
                                   field7,
                                   field8));
    }
};
}

// Generated from C++ controls; do not edit.
#pragma once
#include "jni/support/generated_values.h"
#include "jni/navigation/context/controls.h"
namespace rgn_java::jni::generated {
template <>
struct Codec<rgn_java::jni::navigation::RequestControls> {
    static jobject copy(JNIEnv& env, const rgn_java::jni::navigation::RequestControls& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.peerBytes);
        auto field1 = countValue(value.stateBytes);
        auto field2 = countValue(value.revisionBytes);
        auto field3 = countValue(value.sessionRevisionsBytes);
        auto field4 = countValue(value.worldBytes);
        auto field5 = countValue(value.stopBytes);
        auto field6 = countValue(value.connectorBytes);
        auto field7 = countValue(value.planBytes);
        auto field8 = countValue(value.followingWorldBytes);
        auto field9 = countValue(value.followingSessionBytes);
        auto field10 = countValue(value.destinationBytes);
        return frame.pop(construct(env,
                                   "rgn/internal/jni/navigation/context/RequestControls",
                                   "(JJJJJJJJJJJ)V",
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
                                   field10));
    }
};
}

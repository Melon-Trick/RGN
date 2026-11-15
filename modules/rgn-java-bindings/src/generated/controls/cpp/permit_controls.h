// Generated from C++ controls; do not edit.
#pragma once
#include "jni/support/generated_values.h"
#include "jni/navigation/execution/permit_protection.h"
namespace rgn_java::jni::generated {
template <>
struct Codec<rgn_java::jni::navigation::execution::PermitControls> {
    static jobject copy(JNIEnv& env,
                        const rgn_java::jni::navigation::execution::PermitControls& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.peerBytes);
        return frame.pop(
            construct(env, "rgn/internal/jni/coordination/PermitControls", "(J)V", field0));
    }
};
}

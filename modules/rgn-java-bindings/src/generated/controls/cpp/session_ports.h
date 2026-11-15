// Generated from C++ values; do not edit.
#pragma once
#include "jni/support/generated_values.h"
#include "jni/navigation/session/ports.h"
#include "jni/movement/values.h"
#include <bit>
namespace rgn_java::jni::generated {
template <>
struct Codec<rgn_java::jni::navigation::MixedCrossing> {
    static jobject copy(JNIEnv& env, const rgn_java::jni::navigation::MixedCrossing& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = std::bit_cast<jlong>(value.from.value);
        auto field1 = std::bit_cast<jlong>(value.target.value);
        return frame.pop(
            construct(env, "rgn/navigation/mixed/MixedSession$Crossing", "(JJ)V", field0, field1));
    }
};
template <>
struct Codec<rgn_java::jni::navigation::MixedPorts> {
    static jobject copy(JNIEnv& env, const rgn_java::jni::navigation::MixedPorts& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = movement::revision(env, value.source);
        auto field1 = copyValue(env, value.departure);
        auto field2 = copyValue(env, value.arrival);
        return frame.pop(construct(
            env,
            "rgn/internal/jni/navigation/session/SessionPorts",
            "(Lrgn/support/Revision;Lrgn/navigation/mixed/MixedSession$Crossing;Lrgn/navigation/mixed/MixedSession$Crossing;)V",
            field0,
            field1,
            field2));
    }
};
}

// Generated from C++ input; do not edit.
#pragma once
#include "jni/support/generated_values.h"
#include "jni/navigation/profile/values.h"
#include "jni/motion/steering/choice.h"
#include "jni/movement/values.h"
#include <rgn/planning/regional_movement.h>
#include <bit>
#include "jni/movement/model.h"
#include "jni/navigation/values.h"
namespace rgn_java::jni::generated {
template <>
struct Codec<rgn::RegionalMovementAnchor> {
    static rgn::RegionalMovementAnchor read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type =
            checked(env, env.FindClass("rgn/internal/jni/navigation/regional/RegionalAnchor"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {movement::readRevision(env, input.object("region", "Lrgn/support/Revision;")),
                rgn::SearchState{std::bit_cast<std::uint64_t>(input.wide("local"))}};
    }
};
}

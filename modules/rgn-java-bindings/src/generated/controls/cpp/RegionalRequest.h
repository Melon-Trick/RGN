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
#include "RegionalAnchor.h"
#include "RegionalPort.h"
namespace rgn_java::jni::generated {
template <>
struct Codec<rgn::RegionalMovementRequest> {
    static rgn::RegionalMovementRequest read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type =
            checked(env, env.FindClass("rgn/internal/jni/navigation/regional/RegionalRequest"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {
            readValue<rgn::RegionalMovementAnchor>(
                env,
                input.object("initial", "Lrgn/internal/jni/navigation/regional/RegionalAnchor;")),
            readValue<rgn::RegionalMovementAnchor>(
                env,
                input.object("terminal", "Lrgn/internal/jni/navigation/regional/RegionalAnchor;")),
            [&]() -> std::optional<rgn::RegionalMovementPort> {
                auto selected = optionalValue(env, input.object("port", "Ljava/util/Optional;"));
                return selected ? std::optional<rgn::RegionalMovementPort>{readValue<
                                      rgn::RegionalMovementPort>(env, selected)}
                                : std::nullopt;
            }(),
            rgn::MovementBody{std::bit_cast<std::uint64_t>(input.wide("body"))},
            movement::readRevision(env, input.object("revision", "Lrgn/support/Revision;"))};
    }
};
}

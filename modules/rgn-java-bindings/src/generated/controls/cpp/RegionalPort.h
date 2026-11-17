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
struct Codec<rgn::RegionalMovementPort> {
    static rgn::RegionalMovementPort read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type =
            checked(env, env.FindClass("rgn/internal/jni/navigation/regional/RegionalPort"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {rgn::SearchState{std::bit_cast<std::uint64_t>(input.wide("departure"))},
                rgn::SearchState{std::bit_cast<std::uint64_t>(input.wide("arrival"))},
                readPeer<movement::ModelPeer>(env,
                                              input.object("model", "Lrgn/movement/MovementModel;"),
                                              "rgn/internal/jni/movement/NativeModel")
                    .model,
                input.number("duration"),
                [&]() -> std::optional<rgn::SourceRevision> {
                    auto selected =
                        optionalValue(env, input.object("expectedModel", "Ljava/util/Optional;"));
                    return selected ? std::optional<rgn::SourceRevision>{movement::readRevision(
                                          env, selected)}
                                    : std::nullopt;
                }()};
    }
};
}

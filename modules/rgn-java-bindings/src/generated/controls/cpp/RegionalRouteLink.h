// Generated from C++ input; do not edit.
#pragma once
#include "jni/support/generated_values.h"
#include "jni/navigation/profile/values.h"
#include "jni/motion/steering/choice.h"
#include "jni/movement/values.h"
#include <rgn/planning/regional_route.h>
#include <bit>
#include "jni/movement/model.h"
#include "jni/navigation/values.h"
#include "RegionalPort.h"
namespace rgn_java::jni::generated {
template <>
struct Codec<rgn::RegionalRouteLink> {
    static rgn::RegionalRouteLink read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type =
            checked(env, env.FindClass("rgn/internal/jni/navigation/regional/RegionalRouteLink"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {
            navigation::readAvailability(
                env, input.object("status", "Lrgn/navigation/search/SearchSpace$Availability;")),
            [&]() -> std::optional<rgn::RegionalMovementPort> {
                auto selected = optionalValue(env, input.object("port", "Ljava/util/Optional;"));
                return selected ? std::optional<rgn::RegionalMovementPort>{readValue<
                                      rgn::RegionalMovementPort>(env, selected)}
                                : std::nullopt;
            }()};
    }
};
}

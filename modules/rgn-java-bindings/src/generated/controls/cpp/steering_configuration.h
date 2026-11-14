// Generated from C++ input; do not edit.
#pragma once
#include "jni/support/generated_values.h"
#include "jni/navigation/profile/values.h"
#include "jni/motion/steering/choice.h"
#include "jni/movement/values.h"
#include <rgn/navigation/steering_configuration.h>
namespace rgn_java::jni::generated {
template <>
struct Codec<rgn::SteeringConfiguration> {
    static rgn::SteeringConfiguration read(JNIEnv& env, jobject value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto type = checked(
            env, env.FindClass("rgn/internal/jni/navigation/steering/SteeringConfiguration"));
        requireInstance(env, value, type);
        Record input(env, value);
        return {
            movement::readRevision(env, input.object("revision", "Lrgn/support/Revision;")),
            profile::readChecks(
                env,
                input.object("checks", "Lrgn/navigation/configuration/NavigationSections$Checks;")),
            profile::readExecution(
                env,
                input.object("execution",
                             "Lrgn/navigation/configuration/NavigationSections$Execution;")),
            profile::readSteeringSettings(
                env,
                input.object("steering",
                             "Lrgn/navigation/configuration/NavigationSections$SteeringSettings;")),
            [&]() -> std::optional<rgn::SteeringChoice> {
                auto selected = optionalValue(env, input.object("choice", "Ljava/util/Optional;"));
                return selected
                           ? std::optional<
                                 rgn::
                                     SteeringChoice>{readPeer<steering::ChoicePeer>(
                                                         env,
                                                         selected,
                                                         "rgn/internal/jni/motion/steering/NativeChoice")
                                                         .value}
                           : std::nullopt;
            }(),
            [&]() -> std::optional<rgn::AvoidancePhaseSettings> {
                auto selected =
                    optionalValue(env, input.object("avoidance", "Ljava/util/Optional;"));
                return selected ? std::optional<rgn::AvoidancePhaseSettings>{profile::readAvoidance(
                                      env, selected)}
                                : std::nullopt;
            }()};
    }
};
}

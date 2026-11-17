// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "../../movement/detail/dispatch.h"
#include "../../movement/trajectory.h"
#include "../../movement/values.h"

namespace rgn_java::jni::profile {
namespace {
using rgn::MovementStatus;
constexpr const char* routeModeClass = "rgn/navigation/search/CorridorPreference$Mode";
constexpr const char* routeModeType = "Lrgn/navigation/search/CorridorPreference$Mode;";
constexpr const char* builtinClass = "rgn/navigation/search/CorridorPreference";
constexpr const char* objectiveClass = "rgn/navigation/search/CorridorObjective";
constexpr std::array routeModes{std::pair{"FASTEST", rgn::MovementRouteMode::fastest},
                                std::pair{"CLEARANCE", rgn::MovementRouteMode::clearance},
                                std::pair{"BALANCED", rgn::MovementRouteMode::balanced}};

class CorridorObjective final : public rgn::MovementRouteObjective {
public:
    CorridorObjective(JNIEnv& env, jobject descriptor)
        : dispatch_(env, descriptor),
          score_(dispatch_.method(
              env,
              "scoreCorridor",
              "(Lrgn/navigation/search/CorridorObjective;Lrgn/movement/MovementModel$Candidate;J)Lrgn/navigation/search/CorridorObjective$Score;")) {
    }

    jobject descriptor() const noexcept {
        return dispatch_.callback();
    }

    rgn::MovementRouteCost score(const rgn::MovementCandidate& candidate,
                                 const rgn::MovementModel&,
                                 rgn::MovementTrajectory& trajectory,
                                 rgn::MovementWorld&,
                                 rgn::WorkContext& context) const override {
        if (!context.work.consume(1))
            return {rgn::SearchSourceStatus::workLimit};
        struct Score {
            MovementStatus status;
            double cost{};
        };
        // O(1) temporary state and one callback frame per scored phase.
        // Native trajectory queries and host scratch share the caller's grant.
        // The retained dispatch is shared by captured configurations and plans.
        movement::TrajectoryScope scope(trajectory, candidate, context);
        const auto result = movement::detail::scopedCallback(
            dispatch_,
            scope,
            Score{MovementStatus::callbackFailure},
            [&](JNIEnv& env, jclass type, jobject callback, jlong token) {
                return env.CallStaticObjectMethod(
                    type, score_, callback, movement::candidate(env, candidate), token);
            },
            [](JNIEnv& env, jobject value) {
                Record output(env, value);
                return Score{movement::movementStatus(
                                 env, output.object("detail", "Lrgn/movement/MovementStatus;")),
                             output.number("cost")};
            });
        return {rgn::movementSourceStatus(result.status), result.cost};
    }

private:
    movement::detail::Dispatch dispatch_;
    jmethodID score_;
};
}

rgn::MovementRouteSelection
routePreference(JNIEnv& env, jobject source, std::size_t& remainingControlBytes) {
    required(env, source);
    const auto objective = checked(env, env.FindClass(objectiveClass));
    const bool custom = env.IsInstanceOf(source, objective);
    env.DeleteLocalRef(objective);
    if (custom) {
        // One fixed native control per admitted declaration. Debit the setup's
        // control allowance before taking references. JVM and allocator metadata
        // are outside this byte count, as for the profile's other controls.
        require(sizeof(CorridorObjective) <= remainingControlBytes, Issue::memoryLimit);
        remainingControlBytes -= sizeof(CorridorObjective);
        return std::make_shared<CorridorObjective>(env, source);
    }

    const auto builtin = checked(env, env.FindClass(builtinClass));
    const bool integrated = env.IsInstanceOf(source, builtin);
    env.DeleteLocalRef(builtin);
    require(integrated);
    Record v(env, source);
    const auto mode = v.object("mode", routeModeType);
    for (const auto& [name, native] : routeModes)
        if (enumMatches(env, mode, routeModeClass, name, routeModeType))
            return rgn::MovementRoutePreference{
                native, v.number("preferredClearance"), v.number("clearanceWeight")};
    throw Refusal{Issue::invalidSettings};
}

jobject routePreferenceValue(JNIEnv& env, const rgn::MovementRouteSelection& value) {
    if (const auto* selection =
            std::get_if<std::shared_ptr<const rgn::MovementRouteObjective>>(&value)) {
        const auto* custom = dynamic_cast<const CorridorObjective*>(selection->get());
        require(custom != nullptr);
        return custom->descriptor();
    }
    const auto& mode = std::get<rgn::MovementRoutePreference>(value);
    for (const auto& [name, native] : routeModes)
        if (mode.mode == native)
            return construct(env,
                             builtinClass,
                             "(Lrgn/navigation/search/CorridorPreference$Mode;DD)V",
                             enumValue(env, routeModeClass, name, routeModeType),
                             mode.preferredClearance,
                             mode.clearanceWeight);
    throw Refusal{Issue::invalidSettings};
}
}

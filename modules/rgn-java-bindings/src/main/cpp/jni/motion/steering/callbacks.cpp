// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "registry.h"
#include "../../support/callback_dispatch.h"
#include "../../support/query_context.h"
#include "../../navigation/profile/values.h"
#include "../../geometry/values.h"

namespace rgn_java::jni::steering {
namespace {
using Kind = rgn::SteeringStatus;
Kind resource(ResourceFailure value) {
    switch (value) {
        case ResourceFailure::none:
            return Kind::ready;
        case ResourceFailure::workLimit:
            return Kind::workLimit;
        case ResourceFailure::memoryLimit:
            return Kind::memoryLimit;
        case ResourceFailure::allocationFailure:
            return Kind::allocationFailure;
    }
    return Kind::callbackFailure;
}
class Callback {
public:
    Callback(JNIEnv& env, jobject algorithm, jobject validator, std::size_t maximum)
        : dispatch_(
              env,
              construct(
                  env,
                  "rgn/internal/jni/motion/steering/NativeAlgorithms$Definition",
                  "(Lrgn/motion/steering/SteeringAlgorithm;Lrgn/motion/steering/SteeringAlgorithm$Validator;)V",
                  algorithm,
                  validator),
              "rgn/internal/jni/motion/steering/NativeAlgorithms",
              192),
          maximum_(maximum) {
        calculate_ = dispatch_.method(
            env,
            "calculate",
            "(Lrgn/internal/jni/motion/steering/NativeAlgorithms$Definition;Lrgn/motion/steering/SteeringAlgorithm$Input;Lrgn/navigation/configuration/NavigationSections$SteeringSettings;J)Lrgn/motion/steering/SteeringAlgorithm$Result;");
        validate_ = dispatch_.method(
            env,
            "validate",
            "(Lrgn/internal/jni/motion/steering/NativeAlgorithms$Definition;Lrgn/motion/steering/SteeringAlgorithm$Input;Lrgn/navigation/configuration/NavigationSections$SteeringSettings;J)Lrgn/motion/steering/SteeringAlgorithm$Validation;");
    }
    rgn::SteeringVelocity call(const rgn::SteeringInput& input,
                               const rgn::SteeringSettings& settings,
                               rgn::WorkContext& context,
                               bool validate) const {
        if (inputBytes(input, settings) > maximum_)
            return {Kind::memoryLimit, {}};
        QueryScope scope(context);
        // Fixed native input catalogue: O(1) conversion/ref count, no keys or
        // observed history retained. 192 locals cover the full optional record
        // graph; Java/VM/host payloads excluded from the native descriptor cap.
        auto result = dispatch_.call(
            rgn::SteeringVelocity{Kind::callbackFailure, {}},
            [&](JNIEnv& env, jclass type, jobject callback) {
                const auto output =
                    env.CallStaticObjectMethod(type,
                                               validate ? validate_ : calculate_,
                                               callback,
                                               inputValue(env, input),
                                               profile::steeringValue(env, settings),
                                               scope.token());
                pending(env);
                if (const auto failure = resource(scope.failure()); failure != Kind::ready)
                    return rgn::SteeringVelocity{failure, {}};
                Record record(env, output);
                const auto kind =
                    callbackStatus(env,
                                   record.object("status", "Lrgn/support/Status;"),
                                   record.object("issue", "Lrgn/motion/steering/Steering$Issue;"));
                if (validate)
                    return rgn::SteeringVelocity{kind, {}};
                std::optional<rgn::Vec3> velocity;
                if (const auto value =
                        optionalValue(env, record.object("velocity", "Ljava/util/Optional;"))) {
                    const auto vectorType = checked(env, env.FindClass("rgn/geometry/Vec3"));
                    requireInstance(env, value, vectorType);
                    env.DeleteLocalRef(vectorType);
                    velocity = geometry::vector(env, value);
                }
                return rgn::SteeringVelocity{kind, velocity, record.flag("passiveTranslation")};
            });
        const auto failure = resource(scope.failure());
        return failure == Kind::ready ? result : rgn::SteeringVelocity{failure, {}};
    }

private:
    CallbackDispatch dispatch_;
    const std::size_t maximum_;
    jmethodID calculate_{}, validate_{};
};
}
Functions callbacks(JNIEnv& env, jobject algorithm, jobject validator, std::size_t maximumBytes) {
    auto owner = std::make_shared<Callback>(env, algorithm, validator, maximumBytes);
    Functions result;
    result.calculate = [owner](const auto& input, const auto& settings, auto& context) {
        return owner->call(input, settings, context, false);
    };
    if (validator)
        result.validate = [owner](const auto& input, const auto& settings, auto& context) {
            return owner->call(input, settings, context, true).status;
        };
    return result;
}
std::size_t callbackControlBytes() noexcept {
    return sizeof(Callback);
}
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../values.h"
#include "../../../support/callback_dispatch.h"
#include <rgn/motion/steering_program.h>
namespace rgn_java::jni::steering {
// Standalone preference source, with the same native program binding protocol.
// No world/body/execution is manufactured to adapt a public observation callback.
class ChoiceSource final : public rgn::SteeringObservationSource {
public:
    ChoiceSource(JNIEnv&,
                 jobject,
                 Reader&,
                 const rgn::SteeringSettings&,
                 std::pmr::memory_resource&,
                 std::size_t,
                 rgn::SteeringSettings* observationSettings = nullptr,
                 ResponseCheck responseCheck = ResponseCheck::assertions);
    rgn::SteeringRecipeBinding
    acquire(std::size_t, const rgn::SteeringRecipe&, rgn::WorkBudget&) override;
    static jobject recipe(JNIEnv&, jlong);
    static jboolean consume(JNIEnv&, jlong, jlong);

private:
    CallbackDispatch dispatch_;
    Reader& reader_;
    const rgn::SteeringSettings& settings_;
    std::pmr::memory_resource& memory_;
    const std::size_t maximumBytes_;
    rgn::SteeringSettings* observationSettings_;
    const ResponseCheck responseCheck_;
    jmethodID acquire_{};
};
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../values.h"
#include "../../../support/callback_dispatch.h"
#include <rgn/navigation/steering_execution.h>
#include <rgn/motion/steering_program.h>

namespace rgn_java::jni::steering {
class InputSource final : public rgn::SteeringObservationSource {
public:
    InputSource(JNIEnv&,
                jobject,
                rgn::SteeringMovementWorld&,
                const rgn::MovementObservation&,
                double,
                const rgn::SteeringSettings&,
                std::size_t bytes,
                std::size_t keys,
                std::pmr::memory_resource&);
    rgn::SteeringRecipeBinding
    acquire(std::size_t, const rgn::SteeringRecipe&, rgn::WorkBudget&) override;

private:
    CallbackDispatch dispatch_;
    rgn::SteeringMovementWorld& world_;
    const rgn::MovementObservation& observed_;
    double duration_;
    const rgn::SteeringSettings& settings_;
    std::size_t maximumBytes_, maximumKeys_;
    std::pmr::memory_resource& memory_;
    jmethodID acquire_{};
};
}

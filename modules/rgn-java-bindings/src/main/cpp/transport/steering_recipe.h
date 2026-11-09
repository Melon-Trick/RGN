// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#include "steering_wire.h"
#include <rgn/motion/steering_recipe.h>

namespace rgn_java::steering_wire {
RgnStatus borrowRecipe(const RgnSteeringRecipe*, const rgn::SteeringRecipe*&) noexcept;
rgn::SteeringRecipeBinding bindRecipe(const rgn::SteeringRecipe&,
                                      const RgnSteeringInput&,
                                      const RgnSteeringExtendedComposition*,
                                      rgn::WorkBudget&) noexcept;
} // namespace rgn_java::steering_wire

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#include "steering_wire.h"
#include <rgn/motion/steering_program.h>

namespace rgn_java::steering_wire {
RgnStatus borrowRecipe(const RgnSteeringRecipe*, const rgn::SteeringRecipe*&) noexcept;
// Internal conversion under the caller's existing CallGuard. Public entry points
// still check reentrance before touching handles; this copies only shared state.
RgnStatus copyRecipe(const RgnSteeringRecipe*, std::optional<rgn::SteeringRecipe>&) noexcept;
RgnStatus copyRecipe(const RgnSteeringRecipe*, std::optional<rgn::SteeringChoice>&) noexcept;
const rgn::SteeringRecipe* fixedRecipe(const std::optional<rgn::SteeringChoice>&) noexcept;
RgnSteeringRecipeInfo recipeInfo(const rgn::SteeringRecipe&) noexcept;
// Internal publication under the enclosing CallGuard; may throw on allocation.
RgnSteeringRecipe* shareRecipe(const rgn::SteeringRecipe&);
rgn::SteeringStatus decodeRecipeComposition(const rgn::SteeringRecipe&,
                                            const RgnSteeringInput&,
                                            const RgnSteeringExtendedComposition*,
                                            rgn::WorkBudget&,
                                            CompositionStorage&,
                                            rgn::SteeringComposition&) noexcept;
rgn::SteeringRecipeBinding bindRecipe(const rgn::SteeringRecipe&,
                                      const RgnSteeringInput&,
                                      const RgnSteeringExtendedComposition*,
                                      rgn::WorkBudget&) noexcept;
} // namespace rgn_java::steering_wire

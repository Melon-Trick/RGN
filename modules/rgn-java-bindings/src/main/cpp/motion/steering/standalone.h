// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/steering.h>

namespace rgn_java::steering {
bool weightedTermsFit(std::size_t terms, std::size_t conversionBytes) noexcept;
bool weightedMotionsFit(std::size_t terms,
                        std::size_t motions,
                        std::size_t conversionBytes) noexcept;

rgn::SteeringEvaluation evaluateStandalone(const rgn::SteeringSettings&,
                                           rgn::SourceRevision,
                                           const rgn::MovementState&,
                                           double interval,
                                           std::optional<rgn::SteeringEpoch>,
                                           std::span<const rgn::SteeringTerm>,
                                           const rgn::SteeringComposition*,
                                           rgn::WorkBudget&,
                                           const rgn::SteeringRegistry* = nullptr);
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "plan.h"

namespace rgn_java {
bool validSequenceInput(const RgnGroundInput&) noexcept;
bool chargeBytes(uint64_t& remaining, uint64_t count, std::size_t stride) noexcept;
RgnStatus chargeSampledModels(std::span<const RgnSampledMove>,
                              std::size_t stepCount,
                              uint64_t& remaining) noexcept;
rgn::MovementCreation
convertSampledMove(const RgnSampledMove&,
                   std::span<const RgnSampledStep>,
                   rgn::SourceRevision,
                   rgn::WorkBudget&,
                   rgn::MovementBody,
                   std::pmr::memory_resource& scratch = *std::pmr::new_delete_resource());
} // namespace rgn_java

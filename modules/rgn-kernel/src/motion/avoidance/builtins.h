// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/neighborhood.h>

namespace rgn::neighbor_detail {
NeighborBuild buildBvhNeighbors(std::span<const NeighborObservation>,
                                const NeighborDescription&,
                                NeighborLimits,
                                WorkBudget&,
                                std::pmr::memory_resource&) noexcept;
} // namespace rgn::neighbor_detail

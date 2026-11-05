// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/neighborhood.h>
#include "builtins.h"

namespace rgn {
NeighborPopulationBuilder&
NeighborPopulationBuilder::observations(std::span<const NeighborObservation> value) noexcept {
    observations_ = value;
    return *this;
}
NeighborBuild NeighborPopulationBuilder::build(const NeighborDescription& description,
                                               NeighborLimits limits,
                                               WorkBudget& work,
                                               std::pmr::memory_resource& upstream) const noexcept {
    return neighbor_detail::buildBvhNeighbors(observations_, description, limits, work, upstream);
}
} // namespace rgn

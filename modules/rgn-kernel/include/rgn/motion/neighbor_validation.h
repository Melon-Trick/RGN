// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/neighborhood.h>

namespace rgn {
// Admission shared by indexed sources. These predicates allocate nothing
// and spend no credits; each source charges the corresponding observation or query.
[[nodiscard]] bool validNeighborDescription(const NeighborDescription&) noexcept;
[[nodiscard]] bool validNeighborObservation(const NeighborObservation&, double sampledAt) noexcept;
[[nodiscard]] NeighborStatus neighborQueryStatus(const NeighborDescription&,
                                                 const NeighborQuery&) noexcept;
}

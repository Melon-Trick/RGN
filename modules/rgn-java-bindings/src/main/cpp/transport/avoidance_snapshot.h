// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#include <rgn/motion/avoidance.h>

namespace rgn_java {
RgnStatus neighborStatus(rgn::NeighborStatus) noexcept;

struct PopulationBuildInput {
    rgn::SourceRevision world;
    rgn::NeighborDescription description;
    rgn::NeighborLimits limits;
    rgn::AvoidancePopulationSettings avoidance;
};

RgnStatus buildPopulation(const PopulationBuildInput&,
                          std::span<const RgnGroupStartActor>,
                          rgn::WorkContext&,
                          std::optional<rgn::AvoidancePopulation>&);

RgnStatus borrowPopulation(const RgnAvoidanceSnapshot*,
                           const rgn::AvoidancePopulation*&,
                           rgn::SourceRevision* world = nullptr) noexcept;
} // namespace rgn_java

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "preview.h"
#include <array>

namespace rgn::studio {
struct RegionalPassageLane {
    Vec3 spawn, frontier, goal;
};
struct RegionalPassageSettings {
    std::array<RegionalPassageLane, 2> lanes;
    double phaseDuration, physicalStep, maximumBrakeDuration;
    std::size_t maximumWindowBytes, maximumJointBytes;
};
PreviewDefinition regionalPassagePreview();
RegionalPassageSettings regionalPassageSettings() noexcept;
}

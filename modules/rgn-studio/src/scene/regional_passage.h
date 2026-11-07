// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "preview.h"
#include <array>
#include <cstdint>

namespace rgn::studio {
struct RegionalPassageLane {
    Vec3 spawn, frontier, goal;
    std::optional<Vec3> alternateFrontier{};
};
struct RegionalPassageSettings {
    std::array<RegionalPassageLane, 2> lanes;
    double phaseDuration, physicalStep, maximumBrakeDuration;
    std::size_t maximumWindowBytes, maximumJointBytes;
    std::uint64_t fallbackWork;
    std::size_t passages, faultPassage;
    Vec3 passageStride;
    Aabb regionBounds;
    std::size_t maximumDetailBytes, maximumRegionalBytes;
    std::size_t maximumIndexBytes;
};
PreviewDefinition regionalPassagePreview();
PreviewDefinition groundRegionalPassagePreview(const RegionalPassageSettings&);
RegionalPassageSettings regionalPassageSettings(SceneDomain = SceneDomain::volume) noexcept;
}

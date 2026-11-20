// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "preview.h"
#include <cstdint>
#include <vector>

namespace rgn::studio {
struct RegionalPassageLane {
    Vec3 spawn, frontier, goal;
    std::optional<Vec3> alternateFrontier{};
};
struct PassageStreamingSettings {
    std::size_t cacheBytes, controlBytes;
    std::uint64_t constructionWork, frameWork;
};
struct RegionalPassageSettings {
    std::vector<RegionalPassageLane> lanes;
    double phaseDuration, physicalStep, maximumBrakeDuration;
    std::size_t maximumWindowBytes, maximumJointBytes;
    std::uint64_t fallbackWork;
    std::size_t passages, faultPassage;
    Vec3 passageStride;
    Aabb regionBounds;
    std::size_t maximumDetailBytes, maximumRegionalBytes;
    std::size_t maximumIndexBytes;
    std::size_t availabilityWaitFrames{};
    bool exchangeLanes{true};
    std::optional<std::uint64_t> navigationWork{};
    std::optional<PassageStreamingSettings> streaming{};

    std::size_t laneAt(std::size_t member, std::size_t passage) const noexcept {
        return (member + (exchangeLanes ? passage : 0)) % lanes.size();
    }
};
PreviewDefinition regionalPassagePreview();
PreviewDefinition groundRegionalPassagePreview(const RegionalPassageSettings&);
PreviewDefinition regionalCoursePreview(SceneDomain, const RegionalPassageSettings&);
RegionalPassageSettings regionalPassageSettings(SceneDomain = SceneDomain::volume,
                                                bool parallel = false,
                                                bool streamDetail = false);
}

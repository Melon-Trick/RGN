// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "preview.h"

namespace rgn::studio {
struct RegionalRecoverySettings {
    Vec3 frontier, alternate, departureVelocity;
    double physicalStep, maximumBrakeDuration, stopMarkerRadius;
    std::size_t maximumLookupBytes, maximumWindowBytes, maximumJointBytes;
};
PreviewDefinition regionalRecoveryPreview();
RegionalRecoverySettings regionalRecoverySettings() noexcept;
}

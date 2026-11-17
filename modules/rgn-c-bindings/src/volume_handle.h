// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/world/volume.h>

struct RgnVolumeHandle {
    std::shared_ptr<const rgn::Volume> value;
};

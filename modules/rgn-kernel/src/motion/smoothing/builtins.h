// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/smoothing.h>

namespace rgn::smoothing_detail {
MovementStatus greedyShortcut(SmoothingPass&, WorkContext&);
MovementStatus catmullRom(SmoothingPass&, WorkContext&);
MovementStatus gradientDescent(SmoothingPass&, WorkContext&);
MovementStatus naturalCubic(SmoothingPass&, WorkContext&);
} // namespace rgn::smoothing_detail

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/smoothing.h>

namespace rgn::smoothing_detail {
MovementStatus greedyShortcut(SmoothingPass&, WorkContext&);
MovementStatus catmullRom(SmoothingPass&, WorkContext&);
MovementStatus gradientDescent(SmoothingPass&, WorkContext&);
MovementStatus naturalCubic(SmoothingPass&, WorkContext&);
MovementStatus cubicBSpline(SmoothingPass&, WorkContext&);
MovementStatus adaptiveOptimal(SmoothingPass&, WorkContext&);
MovementStatus adaptiveComfort(SmoothingPass&, WorkContext&);
MovementStatus adaptiveBalanced(SmoothingPass&, WorkContext&);
MovementStatus groundFunnel(SmoothingPass&, WorkContext&);
} // namespace rgn::smoothing_detail

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/steering.h>

namespace rgn::steering_detail {
SteeringVelocity stop(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity seek(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity arrive(const SteeringInput&, const SteeringSettings&, WorkContext&);
} // namespace rgn::steering_detail

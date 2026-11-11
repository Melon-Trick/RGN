// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#include <rgn/motion/steering.h>
#include <memory>

namespace rgn_java::steering_wire {
RgnStatus borrowRegistry(const RgnSteeringRegistry*, const rgn::SteeringRegistry*&) noexcept;
RgnStatus shareRegistry(const RgnSteeringRegistry*,
                        std::shared_ptr<const rgn::SteeringRegistry>&) noexcept;
}

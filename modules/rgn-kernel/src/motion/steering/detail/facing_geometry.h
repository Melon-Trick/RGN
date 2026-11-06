// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/steering.h>

namespace rgn::steering_detail {
enum class MissingDirection {
    refuse,
    brake
};

SteeringStatus facingStatus(const SteeringInput&, const SteeringSettings&) noexcept;
SteeringVelocity attitudeCorrection(const SteeringInput&, const SteeringSettings&) noexcept;
SteeringVelocity faceDirection(const SteeringInput&,
                               const SteeringFacingSettings&,
                               Vec3 direction,
                               MissingDirection) noexcept;
}

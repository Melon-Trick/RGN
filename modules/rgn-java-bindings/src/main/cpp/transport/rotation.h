// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#include <rgn/world/rigid_rotation.h>
namespace rgn_java {
[[nodiscard]] std::optional<rgn::RigidRotation> decodeRotation(const RgnRotationInput&) noexcept;
}

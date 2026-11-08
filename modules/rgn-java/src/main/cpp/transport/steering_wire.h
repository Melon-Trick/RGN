// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#include <rgn/motion/steering.h>

namespace rgn_java::steering_wire {
RgnSteeringEpoch wireEpoch(const rgn::SteeringEpoch&) noexcept;
rgn::SteeringEpoch epoch(const RgnSteeringEpoch&) noexcept;
std::optional<rgn::Vec3> optionalVector(const RgnVec3*) noexcept;
bool validMotion(const RgnSteeringTargetMotion*) noexcept;
rgn::SteeringTarget target(const RgnSteeringTarget&,
                           std::optional<rgn::SteeringTargetMotion>&) noexcept;
rgn::SteeringPredictionSettings predictionSettings(const RgnSteeringPredictionSettings&) noexcept;
rgn::SteeringLeadPrediction leadPrediction(const RgnSteeringLead&) noexcept;
rgn::SteeringFrameObservation frameObservation(const RgnSteeringFrame&) noexcept;
RgnStatus reportStatus(rgn::SteeringStatus, RgnSteeringIssue&) noexcept;
} // namespace rgn_java::steering_wire

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#include <rgn/navigation/steering_execution.h>

namespace rgn_java {
rgn::MovementStatus steeringHostStatus(RgnStatus) noexcept;
rgn::MovementPoseSample sampleHostPose(RgnSampleFollowingPose,
                                       void*,
                                       rgn::SourceRevision,
                                       const rgn::MovementRequest&,
                                       double,
                                       rgn::WorkContext&);
rgn::MovementEndpointResult resolveHostSteering(const rgn::SteeringLocomotionInput&,
                                                rgn::SourceRevision frame,
                                                rgn::WorkContext&,
                                                void* user,
                                                RgnResolveSteeringPhase,
                                                RgnResolveFollowingPhase = nullptr);
rgn::MovementBodyCheck validateHostSteering(const rgn::SteeringLocomotionInput&,
                                            const rgn::MovementCandidate&,
                                            rgn::MovementTrajectory&,
                                            rgn::WorkContext&,
                                            rgn::SourceRevision source,
                                            rgn::SourceRevision frame,
                                            RgnValidateSteeringPhase,
                                            void* user);
} // namespace rgn_java

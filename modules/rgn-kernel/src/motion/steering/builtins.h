// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/steering.h>

namespace rgn::steering_detail {
SteeringVelocity stop(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity seek(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity arrive(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity flee(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity matchVelocity(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity pursue(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity intercept(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity leadTarget(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity evade(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity maintainRange(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity maintainBand(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity strafe(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity orbit(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity ellipticOrbit(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity faceTarget(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity faceVelocity(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity lookAhead(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity matchAttitude(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity alignOrientation(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity matchAngularVelocity(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity maintainPlane(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity moveDirection(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity moveVelocity(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity accelerate(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity matchAcceleration(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity brake(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity coast(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringStatus validateFlee(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringStatus validateMotion(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringStatus validatePrediction(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringStatus validateInterception(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringStatus validateLeadTarget(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity rendezvous(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringStatus validateSpring(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity spring(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringVelocity elasticFollow(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringStatus validateRendezvous(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringStatus validateEvasion(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringStatus validateRange(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringStatus validateOrbit(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringStatus validateEllipticOrbit(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringStatus validatePlane(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringStatus validateDirectionTarget(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringStatus validateVelocityTarget(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringStatus
validateDirectedAccelerationTarget(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringStatus
validateAccelerationTarget(const SteeringInput&, const SteeringSettings&, WorkContext&);
SteeringStatus validateBrakeTarget(const SteeringInput&, const SteeringSettings&, WorkContext&);
} // namespace rgn::steering_detail

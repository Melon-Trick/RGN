// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/steering.h>

namespace rgn::navigation_detail {
inline MovementStatus movementStatus(SteeringStatus status) {
    switch (status) {
        case SteeringStatus::ready:
            return MovementStatus::ready;
        case SteeringStatus::unknownStrategy:
        case SteeringStatus::missingTargetMotion:
        case SteeringStatus::undefinedDirection:
        case SteeringStatus::missingPlane:
        case SteeringStatus::missingFacingObservation:
        case SteeringStatus::incompatibleAxis:
        case SteeringStatus::predictionHorizonExceeded:
        case SteeringStatus::noInterception:
            return MovementStatus::unsupported;
        case SteeringStatus::missingDisplacementPrediction:
        case SteeringStatus::missingRegionCandidate:
        case SteeringStatus::missingFormationTarget:
        case SteeringStatus::missingFieldSample:
        case SteeringStatus::insufficientTrail:
            return MovementStatus::missingData;
        case SteeringStatus::staleTarget:
        case SteeringStatus::staleFacing:
        case SteeringStatus::staleDisplacementPrediction:
            return MovementStatus::stale;
        case SteeringStatus::incompatibleFrame:
        case SteeringStatus::incompatibleInterval:
        case SteeringStatus::discontinuousTrail:
            return MovementStatus::invalidInput;
        case SteeringStatus::invalidSettings:
            return MovementStatus::invalidSettings;
        case SteeringStatus::termLimit:
        case SteeringStatus::trailSampleLimit:
            return MovementStatus::phaseLimit;
        case SteeringStatus::workLimit:
            return MovementStatus::workLimit;
        case SteeringStatus::memoryLimit:
            return MovementStatus::memoryLimit;
        case SteeringStatus::allocationFailure:
            return MovementStatus::allocationFailure;
        case SteeringStatus::callbackFailure:
            return MovementStatus::callbackFailure;
        case SteeringStatus::numericRange:
            return MovementStatus::numericRange;
        default:
            return MovementStatus::invalidInput;
    }
}
} // namespace rgn::navigation_detail

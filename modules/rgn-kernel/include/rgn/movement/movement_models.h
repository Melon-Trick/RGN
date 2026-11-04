// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>
#include <memory>

namespace rgn {
struct TranslationSettings {
    TranslationSettings(double speed,double acceleration,double range,double duration,
        double costRate,double fixedCost,int priority) noexcept
        : maximumSpeed(speed),maximumAcceleration(acceleration),maximumRange(range),
          maximumDuration(duration),costPerSecond(costRate),fixedCost(fixedCost),priority(priority) {}
    double maximumSpeed,maximumAcceleration,maximumRange,maximumDuration,costPerSecond,fixedCost;
    int priority;
};
// Controlled 3D translation in uniform gravity. No endpoint supports/impulses,
// takeoff/landing, attitude or aerodynamic model. Control is omnidirectional;
// maximumControlAcceleration is force per mass, in navigation units/time^2.
// The host still validates its actual body, contacts and force capabilities.
struct FlightSettings {
    FlightSettings(TranslationSettings motion,double controlAcceleration) noexcept
        :motion(motion),maximumControlAcceleration(controlAcceleration){}
    TranslationSettings motion;
    double maximumControlAcceleration;
};
struct JumpSettings {
    JumpSettings(double speed,double acceleration,double range,double launch,double landing,
        double duration,double costRate,double fixedCost,int priority) noexcept
        : maximumHorizontalSpeed(speed),maximumHorizontalAcceleration(acceleration),maximumRange(range),
          maximumLaunchSpeed(launch),maximumLandingSpeed(landing),maximumDuration(duration),
          costPerSecond(costRate),fixedCost(fixedCost),priority(priority) {}
    double maximumHorizontalSpeed,maximumHorizontalAcceleration,maximumRange;
    // Upward takeoff speed and absolute pre-contact landing speed along the
    // gravity axis. The world must also approve the required velocity changes.
    double maximumLaunchSpeed,maximumLandingSpeed,maximumDuration,costPerSecond,fixedCost;
    int priority;
};
struct MovementCreation { MovementStatus status; std::shared_ptr<const MovementModel> model; };
// Immutable configured instances. Retained control/configuration is outside an
// individual preparation's scratch quota, owned by composition/profile.
MovementCreation createWalkModel(TranslationSettings,SourceRevision) noexcept;
MovementCreation createDashModel(TranslationSettings,SourceRevision) noexcept;
MovementCreation createFlightModel(FlightSettings,SourceRevision) noexcept;
MovementCreation createJumpModel(JumpSettings,SourceRevision) noexcept;
} // namespace rgn

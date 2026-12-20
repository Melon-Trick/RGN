// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>
#include <rgn/world/planar_controls.h>

namespace rgn {
enum class PlanarActuation {
    discrete,
    analog
};
enum class PlanarControlGate {
    active,
    protectedPhase,
    discontinuity,
    manual,
    danger,
    stale
};
enum class PlanarDriveStatus {
    ready,
    invalidSettings,
    invalidInput,
    invalidView,
    manual,
    danger,
    stale,
    unreachable
};

struct PlanarDriveResponse {
    double speed, acceleration;
    // Radians per second and radians per second squared, positive toward frame.right.
    double turnRate, turnAcceleration;
    double deadZone; // Per-component analog threshold in [0,1).
};
struct PlanarDriveWeights {
    // Position is normalized by one step at full speed. Velocity and exit
    // errors are normalized by speed. Each term uses squared distance.
    double position, velocity, exit, effort;
    double switchCost, reversalCost, maximumHoldTime;
};
struct PlanarDriveSettings {
    PlanarControlSettings layout;
    PlanarActuation actuation;
    PlanarDriveResponse response;
    PlanarDriveWeights weights;
    [[nodiscard]] bool valid() const noexcept;
};
struct PlanarDriveAxes {
    double longitudinal, lateral;
    friend bool operator==(PlanarDriveAxes, PlanarDriveAxes) = default;
};
// Application evidence for the current observation, never a speculative
// command. Omit on unknown, rejected or not-yet-reconciled delivery.
struct AppliedPlanarControl {
    MovementBody body;
    SourceRevision source, owner;
    std::uint64_t version;
    PlanarDriveAxes axes;
    double heldSince;
};
struct PlanarDriveTarget {
    // World pose and velocity at the END of this step. The host resolves
    // facing independently of travel and supplies the next junction velocity.
    Vec3 position, velocity, facing, exitVelocity;
    double maximumPositionError, minimumExitSpeed;
    // Require alignment before translation. Absence permits turning in motion.
    std::optional<double> alignmentTolerance;
};
struct PlanarDriveInput {
    MovementObservation observed;
    Vec3 viewForward;
    double turnRate, step;
    PlanarDriveTarget target;
    PlanarControlGate gate;
    std::optional<AppliedPlanarControl> applied;
};
struct PlanarDriveCommand {
    PlanarDriveAxes axes;
    double turnRate;
    Vec3 predictedPosition, predictedVelocity;
    bool retained;
};
struct PlanarDriveResult {
    PlanarDriveStatus status;
    std::optional<PlanarDriveCommand> command;
};
// One bounded horizontal response step. No mutation, observation capture,
// collision approval or physical effect. A veto returns no command.
[[nodiscard]] PlanarDriveResult selectPlanarDrive(const PlanarDriveSettings&,
                                                  const PlanarDriveInput&) noexcept;
} // namespace rgn

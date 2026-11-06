// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.Optional;
import rgn.GroundRequest.Vec3;
import rgn.minecraft.probe.PlayerWindow.Reading;

/** Horizontal state reconstruction for the pinned host on verified flat ground. */
record PlayerGroundMotion(float drag, double packetDistance, double maximumStep, double numericTolerance) {
    record Estimate(Vec3 velocity, double maximumError) {}

    PlayerGroundMotion {
        if (!(drag > 0 && drag <= 1) || !Double.isFinite(packetDistance) || packetDistance <= 0
            || !Double.isFinite(maximumStep) || maximumStep <= 2 * packetDistance
            || !Double.isFinite(numericTolerance) || numericTolerance < 0) {
            throw new IllegalArgumentException("Invalid player motion profile");
        }
    }

    // O(1) time and memory for a pair already correlated to adjacent client ticks.
    // Each accepted position can differ from the actual pose by the packet threshold.
    Optional<Estimate> estimate(Reading previous, Reading current) {
        if (!previous.clientGroundFlag() || !current.clientGroundFlag()
            || previous.slipperiness().isEmpty() || !previous.slipperiness().equals(current.slipperiness())) {
            return Optional.empty();
        }
        var before = previous.sample().position();
        var after = current.sample().position();
        double dx = after.x() - before.x();
        double dz = after.z() - before.z();
        double displacement = Math.hypot(dx, dz);
        double positionError = 2 * packetDistance;
        float retention = drag * (float) current.slipperiness().getAsDouble();
        if (before.y() != after.y() || !(retention > 0 && retention <= 1)
            || displacement <= positionError || displacement + positionError > maximumStep) {
            return Optional.empty();
        }
        return Optional.of(new Estimate(new Vec3(dx * retention, 0, dz * retention),
            positionError * retention + numericTolerance));
    }

    boolean corroborated(Reading previous, Reading current, Vec3 clientDisplacement) {
        var before = previous.sample().position();
        var after = current.sample().position();
        return Math.hypot(after.x() - before.x() - clientDisplacement.x(),
            after.z() - before.z() - clientDisplacement.z()) <= 2 * packetDistance + numericTolerance;
    }
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.controls;

import java.util.Optional;
import java.util.OptionalDouble;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.NativePlanarControls;
import rgn.movement.Observation;
import rgn.support.Revision;

/** Typed input and output of the native planar drive policy. */
public final class PlanarDrive {
    private PlanarDrive() {}

    public enum Actuation { DISCRETE, ANALOG }
    public enum Gate { ACTIVE, PROTECTED_PHASE, DISCONTINUITY, MANUAL, DANGER, STALE }
    public enum Status {
        READY,
        INVALID_SETTINGS,
        INVALID_INPUT,
        INVALID_VIEW,
        MANUAL,
        DANGER,
        STALE,
        UNREACHABLE
    }

    public record Response(double speed, double acceleration, double turnRate,
                           double turnAcceleration, double deadZone) {}
    public record Weights(double position, double velocity, double exit, double effort,
                          double switchCost, double reversalCost, double maximumHoldTime) {}
    public record Settings(PlanarControls.Settings layout, Actuation actuation, Response response,
                           Weights weights) {
        public boolean valid() { return NativePlanarControls.validDrive(this); }
    }

    public record Axes(double longitudinal, double lateral) {}
    /** Confirmed input stamped with the observation resulting from the effect. */
    public record Applied(long body, Revision source, Revision owner, long version, Axes axes,
                          double heldSince) {}
    public record Target(Vec3 position, Vec3 velocity, Vec3 facing, Vec3 exitVelocity,
                         double maximumPositionError, double minimumExitSpeed,
                         OptionalDouble alignmentTolerance) {}
    public record Input(Observation observed, Vec3 viewForward, double turnRate, double step,
                        Target target, Gate gate, Optional<Applied> applied) {}
    public record Command(Axes axes, double turnRate, Vec3 predictedPosition,
                          Vec3 predictedVelocity, boolean retained) {}
    public record Result(Status status, Optional<Command> command) {}
}

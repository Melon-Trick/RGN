// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.steering;

import java.util.Objects;
import rgn.internal.jni.motion.steering.NativeStandaloneSteering.WireBudget;
import rgn.motion.steering.Steering.Acceleration;
import rgn.motion.steering.Steering.AngularVelocityTarget;
import rgn.motion.steering.Steering.AttitudeTarget;
import rgn.motion.steering.Steering.Brake;
import rgn.motion.steering.Steering.Coast;
import rgn.motion.steering.Steering.DirectedAcceleration;
import rgn.motion.steering.Steering.Direction;
import rgn.motion.steering.Steering.ExtendedComposition;
import rgn.motion.steering.Steering.FacingObservation;
import rgn.motion.steering.Steering.Orbit;
import rgn.motion.steering.Steering.Velocity;

/** Admits the defined wire footprint of one direct composition. */
final class StandaloneComposition {
    record Layout(long basic, long extended, long extendedReport, long selectionReport,
                  long springRequest, long vector, long target, long facing, long facingObservation,
                  long displacement, long planeCorrection, long drive, long normalVelocity,
                  long radius, long ellipse, long frame, long lead, long angular) {}

    private StandaloneComposition() {}

    // Fixed optional footprint and at most six keys. O(K) admission time for K
    // UTF-16 units, O(1) state, no buffers or observed values retained here.
    static void admit(WireBudget wire, Layout layout, ExtendedComposition value, long maximumKey,
                      boolean basic) {
        wire.charge(basic ? layout.basic() : layout.extended());
        fields(wire, layout, value, maximumKey, basic);
    }

    static void fields(WireBudget wire, Layout layout, ExtendedComposition value, long maximumKey,
                       boolean basic) {
        var axes = value.axes();
        wire.target(axes.target());
        optionalKey(wire, axes.radial(), maximumKey);
        optionalKey(wire, axes.tangential(), maximumKey);
        if (axes.tangentNormal() != null)
            wire.charge(layout.vector());
        if (axes.facing() != null) {
            var facing = axes.facing();
            wire.charge(layout.facing());
            wire.key(facing.strategy(), maximumKey);
            if (facing.observed() != null)
                observation(wire, layout, facing.observed());
            if (facing.planeNormal() != null)
                wire.charge(layout.vector());
            if (facing.reversalAxis() != null)
                wire.charge(layout.vector());
            if (facing.target() != null) {
                wire.charge(layout.target());
                wire.target(facing.target());
            }
            if (facing.prediction() != null) {
                wire.charge(layout.displacement());
                Objects.requireNonNull(facing.prediction().displacement());
                WireBudget.epoch(facing.prediction().epoch());
            }
        }
        if (basic)
            return;
        optionalKey(wire, value.linear(), maximumKey);
        if (value.normal() != null) {
            var normal = value.normal();
            wire.charge(layout.planeCorrection());
            wire.key(normal.strategy(), maximumKey);
            Objects.requireNonNull(normal.origin());
            Objects.requireNonNull(normal.normal());
            WireBudget.epoch(normal.epoch());
        }
        if (value.drive() != null) {
            var drive = value.drive();
            wire.charge(layout.drive());
            wire.key(drive.strategy(), maximumKey);
            WireBudget.epoch(drive.epoch());
            switch (drive.target()) {
            case Direction direction -> Objects.requireNonNull(direction.direction());
            case Velocity velocity -> Objects.requireNonNull(velocity.velocity());
            case DirectedAcceleration acceleration ->
                Objects.requireNonNull(acceleration.direction());
            case Acceleration acceleration -> Objects.requireNonNull(acceleration.acceleration());
            case Brake brake -> {
            }
            case Coast coast -> {
            }
            }
        }
        wire.option(value.terminalSpeedLimit());
        if (value.normalVelocity() != null) {
            wire.charge(layout.normalVelocity());
            Objects.requireNonNull(value.normalVelocity().normal());
            WireBudget.epoch(value.normalVelocity().epoch());
        }
        if (value.orbit() != null)
            orbit(wire, layout, value.orbit());
        if (value.lead() != null) {
            wire.charge(layout.lead());
            Objects.requireNonNull(value.lead().acceleration());
        }
        switch (value.facingTarget()) {
        case AttitudeTarget attitude -> observation(wire, layout, attitude.observation());
        case AngularVelocityTarget angular -> {
            wire.charge(layout.angular());
            Objects.requireNonNull(angular.velocity());
            WireBudget.epoch(angular.epoch());
        }
        case null -> {
        }
        }
        wire.option(value.settings().planeResponseTime());
        wire.option(value.settings().rendezvousResponseTime());
    }

    private static void optionalKey(WireBudget wire, String key, long maximumKey) {
        if (key != null)
            wire.key(key, maximumKey);
    }

    private static void observation(WireBudget wire, Layout layout, FacingObservation observation) {
        wire.charge(layout.facingObservation());
        Objects.requireNonNull(observation.forward());
        Objects.requireNonNull(observation.angularVelocity());
        WireBudget.epoch(observation.epoch());
        if (observation.upHint() != null)
            wire.charge(layout.vector());
    }

    private static void orbit(WireBudget wire, Layout layout, Orbit orbit) {
        if (orbit.planeNormal() != null)
            wire.charge(layout.vector());
        if (orbit.radius() != null) {
            wire.charge(layout.radius());
            WireBudget.epoch(orbit.radius().begin());
        }
        if (orbit.ellipse() != null) {
            wire.charge(layout.ellipse());
            Objects.requireNonNull(orbit.ellipse().firstAxis());
        }
        if (orbit.frame() != null) {
            wire.charge(layout.frame());
            var frame = orbit.frame();
            Objects.requireNonNull(frame.origin());
            Objects.requireNonNull(frame.forward());
            Objects.requireNonNull(frame.upHint());
            Objects.requireNonNull(frame.linearVelocity());
            Objects.requireNonNull(frame.angularVelocity());
            WireBudget.epoch(frame.epoch());
            Objects.requireNonNull(frame.observation());
        }
    }
}

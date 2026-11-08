// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.ArrayList;
import java.util.List;
import java.util.OptionalLong;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;
import rgn.GroundSequenceRequest.SampledStep;
import rgn.minecraft.transport.PlayerWire;

import static rgn.minecraft.probe.Fixture.ZERO;

/** Pinned dry Creative flight from rest, without sprint, at the fixture's fixed +X look. */
record PlayerFlightPrediction(float speed, float inputScale, float horizontalRetention, double deadZone) {
    record Trace(State initial, List<SampledStep> steps) {}

    private static final float INTERNAL_SPEED_FACTOR = 0.5F;
    private static final float VERTICAL_INPUT_FACTOR = 3.0F;
    private static final double VERTICAL_RETENTION = 0.6;
    private static final Bounds REFERENCE_POINT = new Bounds(ZERO, ZERO);

    PlayerFlightPrediction {
        if (!(speed > 0 && speed <= 1) || !(inputScale > 0 && inputScale <= 1)
            || !(horizontalRetention > 0 && horizontalRetention < 1)
            || !Double.isFinite(deadZone) || deadZone <= 0) {
            throw new IllegalArgumentException("Invalid pinned flight physics");
        }
    }

    static double verticalStepLimit(float speed) {
        return verticalInput(speed) / (1 - VERTICAL_RETENTION);
    }

    // O(N) propagation and O(N) retained samples for N bounded client
    // ticks, with O(1) running state. The immutable list copies references;
    // capture and collision checks run under their own grants.
    Trace trace(Vec3 start, boolean forward, int vertical, int driveTicks, int ticks) {
        if (!finite(start) || (!forward && vertical == 0) || vertical < -1 || vertical > 1
            || driveTicks <= 0 || driveTicks >= ticks || ticks > PlayerWire.MAXIMUM_STEPS) {
            throw new IllegalArgumentException("Invalid flight trace interval or input");
        }
        var initial = state(start, ZERO);
        var before = initial;
        var result = new ArrayList<SampledStep>(ticks);
        double thrust = speed * INTERNAL_SPEED_FACTOR * (double) inputScale;
        for (int tick = 1; tick <= ticks; ++tick) {
            boolean drive = tick <= driveTicks;
            // LocalPlayer adds vertical input before LivingEntity filters small
            // velocities. Horizontal acceleration is applied later in travel.
            double dx = filtered(before.velocity().x()) + (drive && forward ? thrust : 0);
            double dy = verticalStep(before.velocity().y(), drive ? vertical : 0);
            var origin = before.position();
            var end = new Vec3(origin.x() + dx, origin.y() + dy, origin.z());
            if (!finite(end)) {
                throw new IllegalArgumentException("Flight trace exceeded its coordinate range");
            }
            var next = state(end, new Vec3(dx * horizontalRetention, dy * VERTICAL_RETENTION, 0));
            result.add(new SampledStep(next, Terrain.between(origin, end, REFERENCE_POINT)));
            before = next;
        }
        if (!before.velocity().equals(ZERO)) {
            throw new IllegalArgumentException("Flight trace exhausted its interval before rest");
        }
        return new Trace(initial, List.copyOf(result));
    }

    int landingTick(double from, double floor, int maximumTicks) {
        if (!(Double.isFinite(from) && Double.isFinite(floor) && from > floor)
            || maximumTicks <= 0 || maximumTicks > PlayerWire.MAXIMUM_STEPS) {
            throw new IllegalArgumentException("Invalid vertical reception envelope");
        }
        double velocity = 0;
        // O(N) time and O(1) memory for N bounded descent ticks.
        for (int tick = 1; tick <= maximumTicks; ++tick) {
            double step = verticalStep(velocity, -1);
            from += step;
            if (from < floor) {
                return tick;
            }
            velocity = step * VERTICAL_RETENTION;
        }
        throw new IllegalStateException("Flight did not reach support within the declared descent horizon");
    }

    private double verticalStep(double velocity, int input) {
        return filtered(velocity + input * (double) verticalInput(speed));
    }

    private static float verticalInput(float speed) {
        return speed * INTERNAL_SPEED_FACTOR * VERTICAL_INPUT_FACTOR;
    }

    private double filtered(double velocity) {
        return Math.abs(velocity) < deadZone ? 0 : velocity;
    }

    private static State state(Vec3 position, Vec3 velocity) {
        return new State(position, velocity, OptionalLong.empty(), 0);
    }

    private static boolean finite(Vec3 value) {
        return Double.isFinite(value.x()) && Double.isFinite(value.y()) && Double.isFinite(value.z());
    }
}

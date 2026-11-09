// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.ArrayList;
import java.util.List;
import java.util.OptionalLong;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.minecraft.transport.PlayerWire;
import rgn.movement.SampledMovementStep;
import rgn.movement.State;

/** Forecasts one forward input and its neutral tail on a uniform host surface. */
final class PlayerStepPrediction {
    record Trace(State initial, List<SampledMovementStep> steps) {}

    private PlayerStepPrediction() {}

    static Trace trace(Terrain terrain, Vec3 start, double supportHeight, double acceleration,
                       float retention, double deadZone, int ticks) {
        if (!(Double.isFinite(acceleration) && acceleration > deadZone
            && Double.isFinite(deadZone) && deadZone > 0 && retention > 0 && retention < 1
            && Double.isFinite(supportHeight) && supportHeight > start.y()
            && ticks > 1 && ticks <= PlayerWire.MAXIMUM_STEPS)) {
            throw new IllegalArgumentException("Invalid bounded step drive");
        }
        long departure = terrain.supportAt(start);
        var first = new Vec3(start.x() + acceleration, supportHeight, start.z());
        long reception = terrain.supportAt(first);
        if (departure == 0 || reception == 0 || reception == departure) {
            throw new IllegalStateException("Step drive has no distinct supported endpoints");
        }
        var initial = new State(start, Fixture.ZERO, OptionalLong.of(departure), 0);
        var support = OptionalLong.of(reception);
        var steps = new ArrayList<SampledMovementStep>(ticks);
        var previous = start;
        double speed = acceleration;
        // O(N) time and retained samples, O(1) propagation state for N
        // declared ticks. The sampled validator checks every predicted contact
        // and sweep separately under the admission work grant.
        for (int tick = 0; tick < ticks; ++tick) {
            var end = new Vec3(previous.x() + speed, supportHeight, start.z());
            double residual = speed * retention;
            var terminal = new State(end, new Vec3(residual, 0, 0), support, 0);
            steps.add(new SampledMovementStep(terminal, new Bounds(previous, end)));
            previous = end;
            speed = residual < deadZone ? 0 : residual;
        }
        if (!steps.getLast().terminal().velocity().equals(Fixture.ZERO)) {
            throw new IllegalArgumentException("Step drive horizon ends before rest");
        }
        return new Trace(initial, List.copyOf(steps));
    }
}

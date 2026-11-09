// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.List;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.movement.Contact;
import rgn.movement.MovementPhase;
import rgn.movement.SampledMovement;
import rgn.movement.SampledMovementStep;
import rgn.navigation.ground.GroundHost;
import rgn.support.Status;

/** Certifies one declared, support-free phase against the captured Volume world. */
final class SampledVolume implements GroundHost {
    private final VolumeTerrain terrain;
    private final SampledMovement move;
    private final List<SampledMovementStep> steps;

    SampledVolume(VolumeTerrain terrain, SampledMovement move) {
        steps = List.copyOf(move.steps());
        if (steps.isEmpty() || move.contact() != Contact.ENDPOINT_SUPPORT || move.initial().support().isPresent()) {
            throw new IllegalArgumentException("Sampled Volume requires a support-free trace");
        }
        this.terrain = terrain;
        this.move = move;
    }

    @Override
    public Sample sample(int polygon, Vec3 worldPoint, long availableWork) {
        return new Sample(Status.UNSUPPORTED, null, 0);
    }

    @Override
    public Validation validate(long body, MovementPhase phase, Bounds reference, long availableWork) {
        if (!terrain.owns(body) || !phase.model().equals(move.model()) || !phase.initial().equals(move.initial())
            || !phase.terminal().equals(steps.getLast().terminal()) || phase.duration() != steps.size()
            || phase.contact() != move.contact()) {
            return new Validation(Status.REFUSED, 0);
        }
        if (!terrain.coversClosedReference(reference)) {
            return new Validation(Status.MISSING_DATA, 0);
        }
        // N ticks plus C queried cells: O(N+C) time with O(1) scratch.
        // Charge each tick and each inspected cell. The trace and capture
        // are immutable inputs and their own storage is charged separately.
        long used = 0;
        for (var step : steps) {
            if (used == availableWork) {
                return new Validation(Status.WORK_LIMIT, used);
            }
            ++used;
            if (step.terminal().support().isPresent()) {
                return new Validation(Status.REFUSED, used);
            }
            var clear = terrain.sweptReference(step.sweep(), availableWork - used);
            used += clear.work();
            if (clear.status() != Status.READY) {
                return new Validation(clear.status(), used);
            }
        }
        return new Validation(Status.READY, used);
    }
}

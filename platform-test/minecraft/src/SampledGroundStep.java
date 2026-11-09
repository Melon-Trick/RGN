// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.movement.MovementPhase;
import rgn.movement.SampledMovement;
import rgn.navigation.ground.GroundHost;
import rgn.support.Status;

/** Restricts the shared sampled proof to one rise followed by supported braking. */
final class SampledGroundStep implements GroundHost {
    private final SampledGround sampled;
    private final boolean withinCapability;

    SampledGroundStep(Terrain terrain, SampledMovement move, double maximumRise) {
        if (!Double.isFinite(maximumRise) || maximumRise < 0) {
            throw new IllegalArgumentException("Ground step needs a bounded rise");
        }
        sampled = new SampledGround(terrain, move);
        var first = move.steps().getFirst().terminal();
        var start = move.initial().position();
        double rise = first.position().y() - start.y();
        double forward = first.position().x() - start.x();
        withinCapability = rise > 0 && rise <= maximumRise && forward != 0
            && start.z() == first.position().z() && move.initial().support().isPresent()
            && first.support().isPresent() && !first.support().equals(move.initial().support())
            && supportedTail(move, forward);
    }

    private static boolean supportedTail(SampledMovement move, double forward) {
        var first = move.steps().getFirst().terminal();
        var previous = first.position();
        // O(N) over the owned trace, O(1) scratch. Collision and contact
        // queries remain in the shared sampled proof under its work grant.
        for (var step : move.steps()) {
            var state = step.terminal();
            var point = state.position();
            if (!first.support().equals(state.support()) || point.y() != first.position().y()
                || point.z() != first.position().z() || (point.x() - previous.x()) * Math.signum(forward) < 0) {
                return false;
            }
            previous = point;
        }
        var velocity = move.steps().getLast().terminal().velocity();
        return velocity.x() == 0 && velocity.y() == 0 && velocity.z() == 0;
    }

    @Override
    public Sample sample(int polygon, Vec3 point, long availableWork) {
        return sampled.sample(polygon, point, availableWork);
    }

    @Override
    public Validation validate(long body, MovementPhase phase, Bounds reference, long availableWork) {
        return withinCapability ? sampled.validate(body, phase, reference, availableWork)
            : new Validation(Status.REFUSED, 0);
    }
}

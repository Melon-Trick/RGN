// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.List;
import rgn.GroundHost;
import rgn.GroundPlanner.Phase;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Contact;
import rgn.GroundRequest.Vec3;
import rgn.GroundSequenceRequest.SampledMove;
import rgn.GroundSequenceRequest.SampledStep;

/** Gives a declared sampled phase a contact and clearance proof over one terrain view. */
final class SampledGround implements GroundHost {
    private final Terrain terrain;
    private final SampledMove movement;
    private final List<SampledStep> steps;

    SampledGround(Terrain terrain, SampledMove movement) {
        this.terrain = terrain;
        this.movement = movement;
        steps = List.copyOf(movement.steps());
        if (steps.isEmpty() || movement.contact() != Contact.TAKEOFF_AND_LANDING) {
            throw new IllegalArgumentException("Sampled ground needs one takeoff and landing trace");
        }
    }

    @Override
    public Sample sample(int polygon, Vec3 worldPoint, long availableWork) {
        return terrain.sample(polygon, worldPoint, availableWork);
    }

    @Override
    public Validation validate(long body, Phase phase, Bounds reference, long availableWork) {
        if (!phase.model().equals(movement.model()) || !phase.initial().equals(movement.initial())
            || !phase.terminal().equals(steps.getLast().terminal()) || phase.duration() != steps.size()
            || phase.contact() != movement.contact()
            || phase.initial().support().isEmpty() || phase.terminal().support().isEmpty()) {
            return new Validation(Status.REFUSED, 0);
        }
        var swept = terrain.sweptSampled(body, reference, availableWork);
        if (swept.status() != Status.READY) {
            return swept;
        }
        // For N ticks, visit the N+1 footprint states under the remaining
        // work grant. Each lookup costs the cells examined, with O(1) scratch.
        // The native whole-body enclosure was checked separately above.
        long used = swept.work();
        var state = movement.initial();
        for (var step : steps) {
            var support = terrain.supportAt(state.position(), availableWork - used);
            used += support.work();
            if (!matches(support, state.support().orElse(0))) {
                return new Validation(failure(support), used);
            }
            state = step.terminal();
        }
        var support = terrain.supportAt(state.position(), availableWork - used);
        return new Validation(matches(support, state.support().orElse(0)) ? Status.READY : failure(support),
            used + support.work());
    }

    private static boolean matches(Terrain.Support support, long expected) {
        return support.status() == (expected == 0 ? Status.ABSENT : Status.READY) && support.id() == expected;
    }

    private static Status failure(Terrain.Support support) {
        return switch (support.status()) {
            case READY, ABSENT -> Status.REFUSED;
            default -> support.status();
        };
    }
}

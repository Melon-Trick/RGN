// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.List;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.minecraft.probe.BlockCollision.Axis;
import rgn.movement.Contact;
import rgn.movement.MovementPhase;
import rgn.movement.SampledMovement;
import rgn.movement.SampledMovementStep;
import rgn.navigation.ground.GroundHost;
import rgn.support.Status;

/** Gives a declared sampled phase a contact and clearance proof over one terrain view. */
final class SampledGround implements GroundHost {
    private final Terrain terrain;
    private final SampledMovement movement;
    private final List<SampledMovementStep> steps;

    SampledGround(Terrain terrain, SampledMovement movement) {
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
    public Validation validate(long body, MovementPhase phase, Bounds reference, long availableWork) {
        if (!terrain.owns(body) || !phase.model().equals(movement.model()) || !phase.initial().equals(movement.initial())
            || !phase.terminal().equals(steps.getLast().terminal()) || phase.duration() != steps.size()
            || phase.contact() != movement.contact()
            || phase.initial().support().isEmpty() || phase.terminal().support().isEmpty()) {
            return new Validation(Status.REFUSED, 0);
        }
        if (!terrain.coversReference(reference)) {
            return new Validation(Status.MISSING_DATA, 0);
        }
        // For N ticks, visit the N+1 footprint states under the remaining
        // work grant. Each lookup costs the cells examined, with O(1) scratch.
        // Each tick additionally checks its two ordered axis sweeps. There is
        // no retained collision buffer and each cell query consumes one credit.
        long used = 0;
        var state = movement.initial();
        for (var step : steps) {
            var support = terrain.supportAt(state.position(), availableWork - used);
            used += support.work();
            if (!matches(support, state.support().orElse(0))) {
                return new Validation(failure(support), used);
            }
            var travel = validateStep(state.position(), step.terminal().position(), availableWork - used);
            used += travel.work();
            if (travel.status() != Status.READY) {
                return new Validation(travel.status(), used);
            }
            state = step.terminal();
        }
        var support = terrain.supportAt(state.position(), availableWork - used);
        return new Validation(matches(support, state.support().orElse(0)) ? Status.READY : failure(support),
            used + support.work());
    }

    private Validation validateStep(Vec3 start, Vec3 end, long availableWork) {
        if (start.z() != end.z()) {
            return new Validation(Status.UNSUPPORTED, 0);
        }
        double vertical = end.y() - start.y();
        var first = BlockCollision.clip(terrain, Axis.VERTICAL, terrain.bodyAt(start, true), vertical, availableWork);
        if (first.status() != Status.READY || first.distance() != vertical) {
            return new Validation(travelStatus(first), first.work());
        }
        double forward = end.x() - start.x();
        var raised = new Vec3(start.x(), end.y(), start.z());
        var second = BlockCollision.clip(terrain, Axis.FORWARD, terrain.bodyAt(raised, true), forward,
            availableWork - first.work());
        return new Validation(second.distance() == forward ? second.status() : travelStatus(second),
            first.work() + second.work());
    }

    private static Status travelStatus(BlockCollision.Travel travel) {
        return travel.status() == Status.READY ? Status.COLLISION : travel.status();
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

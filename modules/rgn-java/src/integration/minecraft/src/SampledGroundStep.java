// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import rgn.GroundHost;
import rgn.GroundPlanner.Phase;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Contact;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;
import rgn.GroundSequenceRequest.SampledMove;
import rgn.minecraft.probe.BlockCollision.Axis;

/** Validates the ordered lift and forward sweep of one declared rising tick. */
final class SampledGroundStep implements GroundHost {
    private final Terrain terrain;
    private final SampledMove move;
    private final State terminal;
    private final double maximumRise;

    SampledGroundStep(Terrain terrain, SampledMove move, double maximumRise) {
        if (move.steps().size() != 1 || move.contact() != Contact.TAKEOFF_AND_LANDING
            || !Double.isFinite(maximumRise) || maximumRise < 0) {
            throw new IllegalArgumentException("Ground step needs a bounded rise and one declared tick");
        }
        this.terrain = terrain;
        this.move = move;
        terminal = move.steps().getFirst().terminal();
        this.maximumRise = maximumRise;
    }

    @Override
    public Sample sample(int polygon, Vec3 point, long availableWork) {
        return new Sample(Status.UNSUPPORTED, null, 0);
    }

    @Override
    public Validation validate(long body, Phase phase, Bounds reference, long availableWork) {
        if (!terrain.owns(body) || !phase.model().equals(move.model()) || !phase.initial().equals(move.initial())
            || !phase.terminal().equals(terminal) || phase.contact() != move.contact() || phase.duration() != 1) {
            return new Validation(Status.REFUSED, 0);
        }
        if (!terrain.coversReference(reference)) {
            return new Validation(Status.MISSING_DATA, 0);
        }
        var start = phase.initial().position();
        var end = terminal.position();
        double rise = end.y() - start.y();
        double forward = end.x() - start.x();
        if (rise <= 0 || rise > maximumRise || forward == 0 || start.z() != end.z()) {
            return new Validation(Status.REFUSED, 0);
        }
        var departure = contact(phase.initial(), availableWork);
        if (departure.status() != Status.READY) {
            return departure;
        }
        long used = departure.work();
        var lift = BlockCollision.clip(terrain, Axis.VERTICAL, terrain.bodyAt(start, true), rise, availableWork - used);
        used += lift.work();
        if (lift.status() != Status.READY || lift.distance() != rise) {
            return new Validation(blocked(lift), used);
        }
        var lifted = Axis.VERTICAL.shift(start, rise);
        var travel = BlockCollision.clip(terrain, Axis.FORWARD, terrain.bodyAt(lifted, true), forward, availableWork - used);
        used += travel.work();
        if (travel.status() != Status.READY || travel.distance() != forward) {
            return new Validation(blocked(travel), used);
        }
        var arrival = contact(terminal, availableWork - used);
        return new Validation(arrival.status(), used + arrival.work());
    }

    private Validation contact(State state, long available) {
        if (state.support().isEmpty()) {
            return new Validation(Status.REFUSED, 0);
        }
        var support = terrain.supportAt(state.position(), available);
        var status = switch (support.status()) {
            case READY -> support.id() == state.support().orElseThrow() ? Status.READY : Status.REFUSED;
            case ABSENT -> Status.REFUSED;
            default -> support.status();
        };
        return new Validation(status, support.work());
    }

    private static Status blocked(BlockCollision.Travel travel) {
        return travel.status() == Status.READY ? Status.COLLISION : travel.status();
    }
}

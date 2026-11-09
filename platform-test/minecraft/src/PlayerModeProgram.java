// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.ArrayList;
import java.util.List;
import java.util.OptionalLong;
import java.util.function.ToLongFunction;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.minecraft.transport.PlayerWire.Mode;
import rgn.minecraft.transport.PlayerWire;
import rgn.movement.Contact;
import rgn.movement.MovementPhase;
import rgn.movement.SampledMovement;
import rgn.movement.SampledMovementStep;
import rgn.movement.State;
import rgn.movement.preparation.MovementSequenceRequest;
import rgn.movement.preparation.PreparationLimits;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.ground.GroundHost;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.minecraft.probe.Fixture.ZERO;
import static rgn.minecraft.probe.PlayerFlightPrediction.verticalVelocity;

/** Host-described motions on a dry uniform floor and in the volume above it. */
record PlayerModeProgram(Leg takeoff, Leg cruise, Leg landing) {
    record Leg(State initial, List<SampledMovementStep> steps, int modeChangeStep) {
        State at(int tick) { return tick == 0 ? initial : steps.get(tick - 1).terminal(); }
        State terminal() { return steps.getLast().terminal(); }
        int duration() { return steps.size(); }
    }

    private static final Bounds REFERENCE_POINT = new Bounds(ZERO, ZERO);

    MovementSequenceRequest request(Revision world, Revision id, long body, double gravity, double tolerance,
                                  PreparationLimits limits, long traceBytes) {
        var moves = List.of(move(1, takeoff, traceBytes), move(2, cruise, traceBytes), move(3, landing, traceBytes));
        var sequence = List.of(phase(0, takeoff), phase(1, cruise), phase(2, landing));
        int maximumDuration = Math.max(takeoff.duration(), Math.max(cruise.duration(), landing.duration()));
        return new MovementSequenceRequest(world, id, body, new Vec3(0, -gravity, 0), takeoff.initial(),
            landing.terminal(), List.of(), moves, sequence,
            new PreparationSettings(tolerance, tolerance, 0, maximumDuration), limits);
    }

    static GroundHost clearance(Terrain terrain) {
        return new GroundHost() {
            @Override
            public Sample sample(int polygon, Vec3 point, long available) {
                return new Sample(Status.UNSUPPORTED, null, 0);
            }

            @Override
            public Validation validate(long body, MovementPhase phase, Bounds reference, long available) {
                var sweep = Terrain.between(reference.minimum(), reference.maximum(), terrain.shape());
                return terrain.owns(body) ? terrain.swept(sweep, available) : new Validation(Status.REFUSED, 0);
            }
        };
    }

    private static SampledMovement move(long id, Leg leg, long traceBytes) {
        return new SampledMovement(new Revision(id, 1), leg.initial(), leg.steps(), Contact.ENDPOINT_SUPPORT, 0, 0,
            traceBytes);
    }

    private static MovementSequenceRequest.Phase phase(int index, Leg leg) {
        return new MovementSequenceRequest.Phase(index, leg.terminal(), leg.duration());
    }

    static PlayerModeProgram build(Vec3 start, PlayerJumpPrediction ground, PlayerFlightPrediction flight,
                                   ToLongFunction<Vec3> support, int toggle, int cruiseDrive, int coast,
                                   int maximumLanding, int quiet) {
        if (toggle < 3 || coast <= 0 || toggle > PlayerWire.MAXIMUM_STEPS - coast
            || maximumLanding <= 0 || quiet <= 0 || maximumLanding > PlayerWire.MAXIMUM_STEPS - quiet) {
            throw new IllegalArgumentException("Invalid connected trajectory horizon");
        }
        var takeoff = lift(start, ground, flight, support, toggle, toggle + coast);
        var cruise = cruise(takeoff.terminal(), flight, cruiseDrive, coast);
        var landing = land(cruise.terminal(), start.y(), flight, support, maximumLanding, quiet);
        return new PlayerModeProgram(takeoff, cruise, landing);
    }

    // Each phase owns one immutable state per client tick. O(N) time and
    // retained samples for N bounded ticks, O(1) propagation state. Physical
    // capture and body-sweep validation are separate from the prediction.
    private static Leg lift(Vec3 start, PlayerJumpPrediction ground, PlayerFlightPrediction flight,
                            ToLongFunction<Vec3> support, int toggle, int ticks) {
        var initial = supported(start, support);
        var steps = new ArrayList<SampledMovementStep>(ticks);
        var position = start;
        double velocity = 0;
        for (int tick = 1; tick <= ticks; ++tick) {
            boolean flying = tick >= toggle;
            double step = flying ? flight.verticalStep(velocity, tick == toggle ? 1 : 0)
                : tick == 1 ? ground.impulse() : ground.filtered(velocity);
            velocity = flying ? verticalVelocity(step) : ground.verticalVelocity(step, false);
            var next = new Vec3(start.x(), position.y() + step, start.z());
            if (!(next.y() > start.y() && Double.isFinite(next.y()))) {
                throw new IllegalStateException("Takeoff left the free volume before rest");
            }
            steps.add(knot(position, free(next, new Vec3(0, velocity, 0), flying ? Mode.FLIGHT : Mode.GROUND)));
            position = next;
        }
        if (velocity != 0) {
            throw new IllegalStateException("Takeoff horizon ends before rest");
        }
        return new Leg(initial, List.copyOf(steps), toggle);
    }

    private static Leg cruise(State start, PlayerFlightPrediction flight, int drive, int ticks) {
        var trace = flight.trace(start.position(), true, 0, drive, ticks);
        var steps = trace.steps().stream().map(step -> {
            var end = step.terminal();
            return new SampledMovementStep(free(end.position(), end.velocity(), Mode.FLIGHT), step.sweep());
        }).toList();
        return new Leg(start, steps, 0);
    }

    private static Leg land(State start, double floor, PlayerFlightPrediction flight, ToLongFunction<Vec3> support,
                            int maximumLanding, int quiet) {
        var steps = new ArrayList<SampledMovementStep>(maximumLanding + quiet);
        var position = start.position();
        double velocity = 0;
        for (int tick = 1; tick <= maximumLanding; ++tick) {
            double step = flight.verticalStep(velocity, -1);
            double height = position.y() + step;
            var end = new Vec3(position.x(), Math.max(height, floor), position.z());
            if (height < floor) {
                var rest = supported(end, support);
                steps.add(knot(position, rest));
                var idle = knot(end, rest);
                for (int index = 0; index < quiet; ++index) {
                    steps.add(idle);
                }
                return new Leg(start, List.copyOf(steps), tick);
            }
            velocity = verticalVelocity(step);
            steps.add(knot(position, free(end, new Vec3(0, velocity, 0), Mode.FLIGHT)));
            position = end;
        }
        throw new IllegalStateException("Flight did not reach support within the declared descent horizon");
    }

    private static State supported(Vec3 position, ToLongFunction<Vec3> support) {
        long id = support.applyAsLong(position);
        if (id == 0) {
            throw new IllegalStateException("Connected trajectory endpoint has no support");
        }
        return new State(position, ZERO, OptionalLong.of(id), hostState(Mode.GROUND));
    }

    private static State free(Vec3 position, Vec3 velocity, Mode mode) {
        return new State(position, velocity, OptionalLong.empty(), hostState(mode));
    }

    static long hostState(Mode mode) { return mode == Mode.FLIGHT ? 1 : 0; }

    private static SampledMovementStep knot(Vec3 previous, State next) {
        return new SampledMovementStep(next, Terrain.between(previous, next.position(), REFERENCE_POINT));
    }
}

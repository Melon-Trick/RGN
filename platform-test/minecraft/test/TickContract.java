// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.Optional;
import java.util.OptionalLong;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.minecraft.probe.TickJourney.Reading;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.ground.GroundPlanner;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.minecraft.probe.Fixture.GOAL;
import static rgn.minecraft.probe.Fixture.POSITION_ERROR;
import static rgn.minecraft.probe.Fixture.START;
import static rgn.minecraft.probe.Fixture.ZERO;
import static rgn.minecraft.probe.TickJourney.length;
import static rgn.minecraft.probe.TickJourney.subtract;

final class TickContract {
    private static final int FIRST_TICK = 31;
    private static final int STOP_AFTER = 32;
    private static final double DEAD_ZONE = .003;
    private static final double RETAINED_SPEED = .55;

    private TickContract() {}

    static void run(GroundPlanner planner) {
        exercise(planner, false);
        exercise(planner, true);
    }

    private static void exercise(GroundPlanner planner, boolean stop) {
        var terrain = TerrainContract.slab();
        var closed = TerrainContract.slabWithWall();
        var initial = new Observation(TerrainContract.BODY, new Revision(1, 1), 1, 0,
            new State(START, ZERO, OptionalLong.of(Terrain.SUPPORT), 0), Optional.empty());
        try (var plan = planner.open(Fixture.request(terrain, initial), terrain)) {
            for (int slice = 0; slice < 128 && plan.report().status() == Status.PLANNING; ++slice) {
                plan.advance(32);
            }
            var prepared = plan.report();
            require(prepared.status() == Status.READY && prepared.phases() == 2, "two fixture phases");
            var execution = plan.admit(new Revision(2, 1));
            var body = new Body(terrain);
            var journey = new TickJourney(execution, terrain, body, snapshot -> body.covered && body.terrain == snapshot,
                initial, FIRST_TICK, (int) prepared.duration());
            if (stop) {
                rejected(() -> journey.start(FIRST_TICK + 1), "unexpected start tick");
                body.covered = false;
                rejected(() -> journey.start(FIRST_TICK), "live collision coverage changed");
                body.covered = true;
                var initialShape = body.shape;
                var high = initialShape.maximum();
                body.shape = new Bounds(initialShape.minimum(), new Vec3(high.x(), high.y() + .25, high.z()));
                rejected(() -> journey.start(FIRST_TICK), "live body or support changed");
                require(body.writes == 0 && execution.report().authority() == Authority.FREE,
                    "clock, coverage and body changes refused before first effect");
                body.shape = initialShape;
            }
            int advances = stop ? STOP_AFTER : (int) prepared.duration();
            for (int step = 0; step < advances; ++step) {
                int tick = FIRST_TICK + step;
                if (stop && step == 0) {
                    body.failAfterWrite = true;
                    rejected(() -> journey.start(tick), "physical write outcome unavailable");
                    require(execution.report().authority() == Authority.UNKNOWN
                        && execution.report().issue() == Issue.OUTCOME_UNKNOWN,
                        "host write may have taken effect");
                } else if (step == 0) {
                    var staged = journey.prepare(tick);
                    require(body.writes == 0 && !journey.awaitingTick() && terrain.covers(staged.sweep()),
                        "prepare returns a checked sweep without a physical effect");
                    journey.publish(staged);
                } else {
                    journey.start(tick);
                }
                body.tick();
                if (stop && step == 0) {
                    rejected(() -> journey.end(tick + 1), "unexpected end tick");
                    body.covered = false;
                    rejected(() -> journey.end(tick), "live collision coverage changed");
                    body.covered = true;
                    long sequence = execution.report().pendingSequence();
                    require(sequence > 0 && execution.report().authority() == Authority.UNKNOWN
                        && execution.report().issue() == Issue.OUTCOME_UNKNOWN,
                        "unknown outcome retains native pending sequence");
                    try {
                        plan.close();
                        throw new AssertionError("closed unresolved native authority");
                    } catch (PlanningException expected) {
                        require(expected.report().status() == Status.AUTHORITY_UNRESOLVED,
                            "refused close while pending");
                    }
                    rejected(() -> journey.start(tick + 1), "prior tick did not settle its command");
                    rejected(() -> journey.requestStopAfterEdit(closed, new Revision(1, 2)),
                        "prior tick did not settle its command");
                    require(execution.report().pendingSequence() == sequence && body.writes == 1,
                        "single effect while reconciling");
                }
                var settled = journey.end(tick);
                require(settled.pendingSequence() == 0
                    && (settled.phase() == Phase.ACTIVE || settled.phase() == Phase.COMPLETED),
                    "successful settlement: " + settled);
            }
            if (stop) {
                var moving = journey.observed();
                var edited = new Revision(1, 2);
                rejected(() -> journey.requestStopAfterEdit(closed, initial.source()),
                    "edited collision source must advance the world revision");
                body.terrain = closed;
                journey.requestStopAfterEdit(closed, edited);
                require(journey.observed().equals(moving), "edit keeps the last confirmed command origin");
                journey.start(FIRST_TICK + advances);
                body.tick();
                var stopped = journey.end(FIRST_TICK + advances);
                require(stopped.phase() == Phase.INTERRUPTED && stopped.authority() == Authority.FREE
                    && body.writes == advances + 1 && journey.observed().state().velocity().equals(ZERO)
                    && journey.observed().source().equals(edited) && stopped.arrival().isEmpty()
                    && body.position.equals(moving.state().position())
                    && length(subtract(body.position, START)) > POSITION_ERROR, "observed stop under the revised world");
                System.out.println("PASS tick ordering, lost outcome reconciliation and revised stop");
            } else {
                var arrived = execution.report();
                require(arrived.phase() == Phase.COMPLETED && arrived.authority() == Authority.FREE
                    && arrived.arrival().orElseThrow().equals(journey.observed())
                    && length(subtract(body.position, GOAL)) <= POSITION_ERROR && body.writes == advances
                    && journey.observed().version() == initial.version() + prepared.phases() + advances,
                    "arrival and junction over two phases: " + arrived);
                System.out.println("PASS same tick driver settles " + advances + " physical steps and two phases");
            }
        }
    }

    private static void rejected(Runnable call, String expected) {
        try {
            call.run();
            throw new AssertionError("expected " + expected);
        } catch (IllegalStateException error) {
            require(expected.equals(error.getMessage()), error.toString());
        }
    }

    private static void require(boolean condition, String label) {
        if (!condition) {
            throw new AssertionError(label);
        }
    }

    private static final class Body implements TickJourney.Body {
        private Vec3 position = START;
        private Vec3 velocity = ZERO;
        private Bounds shape = TerrainContract.SHAPE;
        private Terrain terrain;
        private Vec3 command;
        private boolean covered = true;
        private boolean failAfterWrite;
        private int writes;

        Body(Terrain terrain) {
            this.terrain = terrain;
        }

        @Override
        public Reading read() {
            return new Reading(TerrainContract.BODY, position, shape, velocity, true, true);
        }

        @Override
        public void drive(Vec3 delta) {
            require(command == null, "one physical write per tick");
            command = new Vec3(delta.x(), 0, delta.z());
            ++writes;
            if (failAfterWrite) {
                failAfterWrite = false;
                throw new IllegalStateException("physical write outcome unavailable");
            }
        }

        private void tick() {
            require(command != null, "simulated tick requires a command");
            // Test-only dead zone and residual velocity exercise observed
            // displacement without using the native endpoint as a receipt.
            double x = Math.abs(command.x()) < DEAD_ZONE ? 0 : command.x();
            double z = Math.abs(command.z()) < DEAD_ZONE ? 0 : command.z();
            position = new Vec3(position.x() + x, position.y(), position.z() + z);
            velocity = new Vec3(x * RETAINED_SPEED, 0, z * RETAINED_SPEED);
            command = null;
        }
    }
}

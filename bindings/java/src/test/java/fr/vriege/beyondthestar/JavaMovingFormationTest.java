package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.NavigationTransform;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.coordination.FormationShape;
import fr.vriege.beyondthestar.navigation.coordination.ReservationStatus;
import fr.vriege.beyondthestar.navigation.coordination.TimedPoint;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.navigation.movement.MovingFormationAgent;
import fr.vriege.beyondthestar.navigation.movement.MovingFormationConfig;
import fr.vriege.beyondthestar.navigation.movement.MovingFormationFailure;
import fr.vriege.beyondthestar.navigation.movement.MovingFormationMode;
import fr.vriege.beyondthestar.navigation.movement.MovingFormationResult;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConstraint;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConstraintStamp;
import fr.vriege.beyondthestar.runtime.ExecutionControl;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.util.List;
import java.util.concurrent.atomic.AtomicBoolean;

final class JavaMovingFormationTest {
    private JavaMovingFormationTest() {}

    private static void require(boolean condition, String why) {
        if (!condition) throw new AssertionError(why);
    }

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        JavaEngineMovingFormationTest.run(sdk);
        var fail = new AtomicBoolean();
        var oracle = new TrajectoryConstraint() {
            public TrajectoryConstraintStamp stamp() {
                return new TrajectoryConstraintStamp(NavigationDomains.VOLUME, 42, 0);
            }

            public boolean contains(Vec3 point) {
                return Math.abs(point.y()) <= 5 && Math.abs(point.z()) <= 5;
            }

            public boolean permitsSegment(Vec3 from, Vec3 to, float radius) {
                if (fail.get()) throw new IllegalStateException("moving-formation-oracle");
                return contains(from)
                        && contains(to)
                        && Math.abs(from.y()) + radius <= 5
                        && Math.abs(to.y()) + radius <= 5
                        && Math.abs(from.z()) + radius <= 5
                        && Math.abs(to.z()) + radius <= 5;
            }
        };
        var config = MovingFormationConfig.configure(s -> s.behavior(MovingFormationMode.ADAPTIVE)
                .layout(l -> l.shape(FormationShape.LINE).spacing(2))
                .timing(t -> t.step(1f / 30f).steps(20000).hold(1))
                .probe(6, .01f)
                .anticipation(3)
                .frames(32)
                .checks(100000));
        var profile =
                new AgentProfile(List.of(NavigationDomains.VOLUME), List.of(), .2f, 1.8f, 1.5f, 4, 4, 40, 3, false);
        var guide = List.of(
                NavigationTransform.at(Vec3.ZERO),
                NavigationTransform.at(new Vec3(3, 0, 0)),
                NavigationTransform.at(new Vec3(6, 0, 0)));
        try (var terrain = sdk.retainConstraint(oracle);
                var table = sdk.reservations(s -> s.maximumAgents(8))) {
            var agents = List.of(
                    new MovingFormationAgent(
                            1, profile, MovementState.stationaryAt(new Vec3(0, -1, 0)), terrain, .2f, .2f),
                    new MovingFormationAgent(
                            2, profile, MovementState.stationaryAt(new Vec3(0, 1, 0)), terrain, .2f, .2f));
            try (var programBudget = sdk.retainedMemoryBudget(64 * 1024 * 1024);
                    var program = sdk.prepareMovingFormation(
                            agents, guide, config, ExecutionControl.defaults().memory(programBudget))) {
                var timeline = program.snapshot();
                require(timeline.status() == PathResultStatus.SUCCESS, "retained native program");
                var states = agents.stream().map(MovingFormationAgent::observed).toList();
                long point = 0;
                try (var stepBudget = sdk.retainedMemoryBudget(1)) {
                    try {
                        program.stepAt(
                                point,
                                states,
                                null,
                                0,
                                ExecutionControl.defaults().memory(stepBudget));
                        throw new AssertionError("explicit step budget B must not be replaced by program budget A");
                    } catch (NativeException expected) {
                        require(expected.status() == NativeStatus.BUDGET_EXCEEDED, "step quota refusal is typed");
                    }
                    require(stepBudget.info().usedBytes() == 0, "refused step releases its own ledger");
                }

                try (var cancellation = sdk.cancellationToken()) {
                    cancellation.cancel();
                    var refused = program.stepAt(
                            point, states, null, 0, ExecutionControl.defaults().cancellation(cancellation));
                    require(
                            refused.status() == PathResultStatus.CANCELLED
                                    && refused.states().isEmpty(),
                            "cancelled group has no partial states");
                }
                for (int tick = 0; tick < timeline.tracks().getFirst().points().size(); ++tick) {
                    var next = program.stepAt(point, states);
                    require(
                            next.status() == PathResultStatus.SUCCESS
                                    && next.states().size() == agents.size(),
                            "native common group step");
                    point = next.nextPoint();
                    states = next.states();
                    for (int member = 0; member < states.size(); ++member)
                        require(
                                states.get(member)
                                        .position()
                                        .equals(timeline.tracks()
                                                .get(member)
                                                .points()
                                                .get(Math.toIntExact(point))
                                                .position()),
                                "exact retained forecast/live position");
                    if (next.completed()) break;
                }
                require(states.getFirst().position().x() == 6, "retained program reaches physical endpoint");
            }
            var built = sdk.movingFormation(agents, guide, config);
            require(
                    built.status() == PathResultStatus.SUCCESS
                            && built.legs() == 1
                            && built.tracks().size() == 2
                            && built.frames().size() == 3
                            && !built.restoration().attempted()
                            && built.restoration().status() == PathResultStatus.SUCCESS
                            && built.restoration().failure() == MovingFormationFailure.NONE,
                    "Java shares native synchronized physical formation");
            var legacy = new MovingFormationResult(
                    built.status(),
                    built.failure(),
                    built.checks(),
                    built.steps(),
                    built.legs(),
                    built.failedAgent(),
                    built.failedFrame(),
                    built.admission(),
                    built.frames(),
                    built.tracks());
            require(legacy.equals(built), "legacy constructor preserves a result without restoration");
            var first = built.tracks().getFirst().points();
            var second = built.tracks().get(1).points();
            require(
                    first.size() == second.size() && first.getLast().position().x() == 6,
                    "Java receives complete real trajectory samples");
            for (int i = 0; i < first.size(); ++i)
                require(
                        first.get(i).seconds() == second.get(i).seconds()
                                && first.get(i).position().x()
                                        == second.get(i).position().x(),
                        "Java trajectories retain exact shared progress");
            require(table.advance(7, 0) == ReservationStatus.SUCCESS, "Java moving world");
            var admitted = table.movingFormation(7, agents, guide, config);
            require(
                    admitted.status() == PathResultStatus.SUCCESS
                            && table.info().agents() == 2,
                    "Java native atomic group publication");
            var before = table.sample(7, 1, 1);
            require(
                    table.reserve(
                                            7,
                                            99,
                                            .2f,
                                            List.of(
                                                    new TimedPoint(new Vec3(3, 0, 0), 0),
                                                    new TimedPoint(new Vec3(3, 0, 0), 100)))
                                    .status()
                            == ReservationStatus.SUCCESS,
                    "Java untouched owner remains in passage");
            // A narrower requested layout collides with the untouched owner and cannot partially
            // replace either previously admitted trajectory.
            var refused = table.movingFormation(
                    7,
                    agents,
                    guide,
                    s -> s.layout(l -> l.shape(FormationShape.COLUMN).spacing(2))
                            .timing(t -> t.step(1f / 30f).steps(20000).hold(1)));
            require(
                    refused.status() != PathResultStatus.SUCCESS
                            && refused.tracks().isEmpty()
                            && table.sample(7, 1, 1).equals(before),
                    "Java refusal preserves all old reservations");
            fail.set(true);
            try {
                sdk.movingFormation(agents, guide, config);
                throw new AssertionError("moving formation oracle exception lost");
            } catch (RuntimeException expected) {
                Throwable cause = expected;
                while (cause.getCause() != null) cause = cause.getCause();
                require(
                        "moving-formation-oracle".equals(cause.getMessage()),
                        "retained Java callback errors survive the native result lifetime");
            }
            fail.set(false);
            require(
                    sdk.movingFormation(agents, guide, config).failure() == MovingFormationFailure.NONE,
                    "callback failure does not poison the next native call");
        }
    }
}

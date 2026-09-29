package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.NavigationTransform;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.coordination.FormationShape;
import fr.vriege.beyondthestar.navigation.coordination.ReservationExecution;
import fr.vriege.beyondthestar.navigation.coordination.ReservationStatus;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineAgentState;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineConfig;
import fr.vriege.beyondthestar.navigation.engine.NavigationReservationObservation;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.navigation.movement.MovingFormationConfig;
import fr.vriege.beyondthestar.navigation.movement.MovingFormationMode;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.ExecutionControl;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.util.List;

final class JavaEngineMovingFormationTest {
    private JavaEngineMovingFormationTest() {}

    private static void require(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }

    static void run(BeyondTheStars sdk) {
        replay(sdk, false);
        replay(sdk, true);
    }

    private static void replay(BeyondTheStars sdk, boolean reverse) {
        var bounds = new Bounds3(new Vec3(-12, -12, -4), new Vec3(12, 12, 4));
        float dt = 1f / 30f;
        var config = MovingFormationConfig.configure(s -> s.behavior(MovingFormationMode.RIGID)
                .layout(l -> l.shape(FormationShape.LINE).spacing(2.4f))
                .timing(t -> t.step(dt).steps(40000).hold(2))
                .probe(3, .01f));
        try (var engine = sdk.createNavigationEngine(NavigationEngineConfig.defaults());
                var volume = sdk.createVolume(
                        VolumeConfig.configure(bounds, s -> s.voxelSize(.5f).obstaclePadding(0)));
                var table = sdk.reservations(s -> s.maximumPoints(250000));
                var first = engine.agent(s -> s.flight().radius(.2f).height(.4f).speed(2));
                var second =
                        engine.agent(s -> s.flight().radius(.2f).height(.4f).speed(2))) {
            engine.addVolume(volume);
            require(table.advance(1, 0) == ReservationStatus.SUCCESS, "Engine formation clock");
            var agents = List.of(first, second);
            var states = List.of(
                    MovementState.stationaryAt(new Vec3(reverse ? 4 : -4, -1.2f, 0)),
                    MovementState.stationaryAt(new Vec3(reverse ? 4 : -4, 1.2f, 0)));
            for (int member = 0; member < agents.size(); ++member) {
                agents.get(member)
                        .navigate(
                                states.get(member).position(),
                                new Vec3(reverse ? -4 : 4, member == 0 ? -1.2f : 1.2f, 0));
                agents.get(member)
                        .reservations(
                                ReservationExecution.of(table, 1, member + 1).body(.25f, new Vec3(0, 0, .2f)));
            }
            var observations = List.of(
                    new NavigationReservationObservation(first, states.get(0)),
                    new NavigationReservationObservation(second, states.get(1)));
            var guide = List.of(
                    NavigationTransform.at(new Vec3(reverse ? 4 : -4, 0, 0)),
                    NavigationTransform.at(new Vec3(0, 2, 0)),
                    NavigationTransform.at(new Vec3(reverse ? -4 : 4, 0, 0)));
            try (var programBudget = sdk.retainedMemoryBudget(64 * 1024 * 1024);
                    var program = engine.prepareMovingFormation(
                            table,
                            observations,
                            guide,
                            config,
                            ExecutionControl.defaults().memory(programBudget))) {
                var timeline = program.snapshot();
                require(timeline.status() == PathResultStatus.SUCCESS, "Java Engine admits complete curved formation");
                long point = 0;
                try (var stepBudget = sdk.retainedMemoryBudget(1)) {
                    try {
                        engine.updateMovingFormation(
                                program,
                                observations,
                                ExecutionControl.defaults().memory(stepBudget));
                        throw new AssertionError("explicit step budget B must not be replaced by program budget A");
                    } catch (NativeException expected) {
                        require(expected.status() == NativeStatus.BUDGET_EXCEEDED, "step quota refusal is typed");
                    }
                    require(stepBudget.info().usedBytes() == 0, "refused step releases its own ledger");
                }

                boolean completed = false;
                for (int tick = 0; tick < timeline.tracks().getFirst().points().size() && !completed; ++tick) {
                    table.advance(
                            1,
                            timeline.tracks()
                                    .getFirst()
                                    .points()
                                    .get(Math.toIntExact(point))
                                    .seconds());
                    require(
                            !first.update(states.getFirst(), dt).movement().valid(),
                            "individual movement cannot bypass common cursor");
                    if (point == 6) {
                        var bad = MovementState.stationaryAt(new Vec3(100, 100, 100));
                        var refusal = engine.updateMovingFormation(
                                program,
                                List.of(observations.getFirst(), new NavigationReservationObservation(second, bad)));
                        require(
                                refusal.status() != PathResultStatus.SUCCESS
                                        && refusal.states().isEmpty(),
                                "one displaced member refuses whole Engine tick");
                        try (var token = sdk.cancellationToken()) {
                            token.cancel();
                            var cancelled = engine.updateMovingFormation(
                                    program,
                                    observations,
                                    ExecutionControl.defaults().cancellation(token));
                            require(
                                    cancelled.status() == PathResultStatus.CANCELLED
                                            && cancelled.states().isEmpty(),
                                    "cancelled Engine tick preserves group cursor");
                        }
                    }
                    var step = engine.updateMovingFormation(program, observations);
                    require(
                            step.status() == PathResultStatus.SUCCESS
                                    && step.nextPoint() == point + 1
                                    && step.states().size() == 2,
                            "native Engine common cursor advances exactly once");
                    point = step.nextPoint();
                    states = step.states();
                    completed = step.completed();
                    for (int member = 0; member < 2; ++member) {
                        var sample = timeline.tracks().get(member).points().get(Math.toIntExact(point));
                        require(
                                states.get(member).position().equals(sample.position()),
                                "Java Engine matches retained physical forecast exactly");
                        var reserved = table.sample(1, member + 1, sample.seconds());
                        var position = states.get(member).position();
                        require(
                                reserved.position().equals(new Vec3(position.x(), position.y(), position.z() + .2f)),
                                "Java occupancy keeps physical body offset");
                    }
                    observations = List.of(
                            new NavigationReservationObservation(first, states.get(0)),
                            new NavigationReservationObservation(second, states.get(1)));
                }
                require(
                        completed
                                && first.status().state() == NavigationEngineAgentState.SUCCEEDED
                                && second.status().state() == NavigationEngineAgentState.SUCCEEDED,
                        "Java Engine whole-group lifecycle reaches endpoint");
                first.cancel();
                require(
                        engine.updateMovingFormation(program, observations).status() != PathResultStatus.SUCCESS,
                        "cancelled member invalidates retained native group");
            }
        }
    }
}

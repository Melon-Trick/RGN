package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.TriangleMesh;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.coordination.ReservationExecution;
import fr.vriege.rgn.navigation.coordination.ReservationRouteAlgorithm;
import fr.vriege.rgn.navigation.engine.NavigationEngineAgentState;
import fr.vriege.rgn.navigation.engine.NavigationReservationObservation;
import fr.vriege.rgn.navigation.ground.GroundNavigationConfig;
import fr.vriege.rgn.navigation.movement.MovementControllerConfig;
import fr.vriege.rgn.navigation.movement.MovementState;
import fr.vriege.rgn.navigation.query.PathResultStatus;
import java.util.List;

/** Exercises the new strategy through Java FFM, C transport and the shared native Engine. */
final class JavaArrivalSubregionsTest {
    private JavaArrivalSubregionsTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    static void run() {
        var sdk = RGN.loadDefault();
        var geometry =
                new TriangleMesh(new float[] {-16, -16, 0, 16, 16, 0, -16, 16, 0, -16, -16, 0, 16, -16, 0, 16, 16, 0});
        try (var engine = sdk.createNavigationEngine();
                var table = sdk.reservations(s -> s.maximumAgents(8)
                        .maximumPoints(65536)
                        .delayStepSeconds(.125)
                        .maximumDelaySteps(128));
                var first = engine.agent(s -> s.radius(.3F)
                        .height(.6F)
                        .speed(2)
                        .movement(MovementControllerConfig.defaults().arrivalRadius(3)));
                var second = engine.agent(s -> s.radius(.3F)
                        .height(.6F)
                        .speed(2)
                        .movement(MovementControllerConfig.defaults().arrivalRadius(3)))) {
            engine.buildGround(
                    geometry,
                    new Bounds3(new Vec3(-16, -16, -1), new Vec3(16, 16, 4)),
                    GroundNavigationConfig.defaults());
            table.advance(1, 0);
            var agents = List.of(first, second);
            var states = new MovementState[] {
                MovementState.stationaryAt(new Vec3(-8, -2, 0)), MovementState.stationaryAt(new Vec3(-8, 2, 0))
            };
            for (int i = 0; i < agents.size(); ++i)
                agents.get(i)
                        .reservations(ReservationExecution.of(table, 1, i + 1).body(.3F, new Vec3(0, 0, .3F)));
            var goal = new Vec3(8, 0, 0);
            var accepted = engine.navigateReservationCatalog(
                    table,
                    List.of(
                            new NavigationReservationObservation(first, states[0]),
                            new NavigationReservationObservation(second, states[1])),
                    List.of(goal, goal),
                    s -> s.strategy(ReservationRouteAlgorithm.ARRIVAL_SUBREGIONS),
                    s -> s.cbs(c -> c.expansions(8000000))
                            .step(.03125F)
                            .steps(8192)
                            .points(65536)
                            .delay(true)
                            .margin(.05F));
            check(
                    accepted.recovery().status() == PathResultStatus.SUCCESS
                            && accepted.fineQueries() == 8
                            && accepted.preparedRoutes() > 2,
                    "FFM shared Ground subset catalog admitted");
            boolean[] arrived = {false, false};
            float dt = .03125F;
            for (int frame = 0; frame < 8192 && !(arrived[0] && arrived[1]); ++frame) {
                table.advance(1, frame * (double) dt);
                for (int i = 0; i < agents.size(); ++i) {
                    if (arrived[i]) continue;
                    var command = agents.get(i).update(states[i], dt);
                    check(
                            command.movement().valid() && command.destination().equals(goal),
                            "FFM subset retains caller destination");
                    var motion = command.movement();
                    var p = states[i].position();
                    var v = motion.desiredVelocity();
                    states[i] = new MovementState(
                            new Vec3(p.x() + v.x() * dt, p.y() + v.y() * dt, p.z() + v.z() * dt),
                            motion.desiredVelocity(),
                            motion.desiredAcceleration(),
                            motion.desiredForward(),
                            motion.desiredUp());
                    arrived[i] = command.state() == NavigationEngineAgentState.SUCCEEDED;
                }
            }
            check(arrived[0] && arrived[1], "FFM subset controllers arrive");
        }
    }
}

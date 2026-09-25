package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.NavigationTransform;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.coordination.CongestionScope;
import fr.vriege.beyondthestar.navigation.coordination.FormationShape;
import fr.vriege.beyondthestar.navigation.coordination.FormationSlot;
import fr.vriege.beyondthestar.navigation.coordination.MotionScheduleConfig;
import fr.vriege.beyondthestar.navigation.coordination.ReservationExecution;
import fr.vriege.beyondthestar.navigation.coordination.ReservationRecoveryConfig;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineAgentState;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineConfig;
import fr.vriege.beyondthestar.navigation.engine.NavigationReservationObservation;
import fr.vriege.beyondthestar.navigation.engine.TrafficConfig;
import fr.vriege.beyondthestar.navigation.engine.TrafficDecision;
import fr.vriege.beyondthestar.navigation.models.DrivenConfig;
import fr.vriege.beyondthestar.navigation.models.DrivenState;
import fr.vriege.beyondthestar.navigation.models.MotionControl;
import fr.vriege.beyondthestar.navigation.models.MotionState;
import fr.vriege.beyondthestar.navigation.models.MotionStep;
import fr.vriege.beyondthestar.navigation.movement.MovementSupport;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConstraintStamp;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import java.util.List;

final class JavaEngineDrivenTest {
    private JavaEngineDrivenTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var bounds = new Bounds3(new Vec3(-12, -12, -4), new Vec3(12, 12, 4));
        var origin = new Vec3(-4, 0, 0);
        var goal = new Vec3(4, 0, 0);
        var state = new DrivenState(
                new MotionStep(
                        new MotionState(origin, new Vec3(1, 0, 0), new Vec3(0, 0, 1), Vec3.ZERO, Vec3.ZERO, 0, 0),
                        Vec3.ZERO,
                        Vec3.ZERO,
                        0,
                        0,
                        false),
                MotionControl.defaults(),
                Vec3.ZERO,
                MovementSupport.UNKNOWN);
        float dt = 1f / 60f;
        var config = DrivenConfig.configure(c -> c.parking());
        var schedule =
                MotionScheduleConfig.configure(c -> c.step(dt).steps(4096).hold(2));
        var recovery = ReservationRecoveryConfig.configure(
                c -> c.step(dt).steps(4096).points(10000).hold(2));
        try (var volume = sdk.createVolume(
                        VolumeConfig.configure(bounds, c -> c.voxelSize(.5f).obstaclePadding(0)));
                var engine = sdk.createNavigationEngine(NavigationEngineConfig.defaults());
                var agent =
                        engine.agent(c -> c.flight().radius(.25f).height(.5f).speed(2));
                var model = sdk.motionModels().groundVehicle();
                var table = sdk.reservations(c -> c.maximumPoints(10000));
                var traffic = sdk.congestion(c -> c.scope(CongestionScope.WORLD))) {
            engine.addVolume(volume);
            agent.navigate(origin, goal);
            var preview = agent.drivenSchedule(model, state, c -> c.parking(), schedule);
            check(preview.status() == PathResultStatus.SUCCESS, "Engine Java physical preview");
            table.advance(1, 0);
            agent.reservations(ReservationExecution.of(table, 1, 1).body(.25f, Vec3.ZERO));
            var observations = List.of(new NavigationReservationObservation(agent, model, state, c -> c.parking()));
            check(
                    engine.recoverReservations(table, observations, recovery).status() == PathResultStatus.SUCCESS,
                    "physical Engine recovery");
            check(
                    engine.replanReservations(table, observations, recovery).status() == PathResultStatus.SUCCESS,
                    "physical Engine replan");
            check(
                    engine.navigateReservations(table, observations, List.of(goal), recovery)
                                    .status()
                            == PathResultStatus.SUCCESS,
                    "physical Engine goal publication");
            var formation = engine.navigateFormation(
                    table,
                    observations,
                    NavigationTransform.at(Vec3.ZERO),
                    c -> c.shape(FormationShape.CUSTOM),
                    List.of(new FormationSlot(91, goal, 1)),
                    c -> c.step(dt).steps(4096).points(10000).hold(2));
            check(
                    formation.placement().info().status() == PathResultStatus.SUCCESS
                            && formation.admission().status() == PathResultStatus.SUCCESS,
                    "physical formation cost and admission");
            traffic.advance(new TrajectoryConstraintStamp(NavigationDomains.VOLUME, 91, 1), 0);
            engine.congestion(traffic);
            var compared = engine.reconsiderReservations(
                    table,
                    observations,
                    TrafficConfig.configure(c -> c.forecastTimeStep(dt).maximumForecastSteps(4096)),
                    recovery);
            check(
                    compared.traffic().decision() == TrafficDecision.RETAINED
                            && compared.current().status() == PathResultStatus.SUCCESS
                            && compared.candidate().status() == PathResultStatus.SUCCESS,
                    "physical collective traffic comparison");
            for (int i = 0; i < preview.steps(); ++i) {
                table.advance(1, (double) i * dt);
                var frame = agent.drive(model, state, dt, config);
                check(frame.movement().movement().valid(), "physical Engine frame");
                state = frame.movement().next();
                check(
                        state.motion()
                                .state()
                                .position()
                                .equals(preview.points().get(i + 1).position()),
                        "physical Engine exact replay");
            }
            check(agent.status().state() == NavigationEngineAgentState.SUCCEEDED, "physical arrival lifecycle");
            check(state.equals(preview.terminal()), "complete model terminal state");
        }
    }
}

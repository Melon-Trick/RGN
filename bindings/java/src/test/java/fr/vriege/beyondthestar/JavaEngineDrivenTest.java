package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.NavigationTransform;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.NavigationActions;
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
import fr.vriege.beyondthestar.navigation.engine.actions.NavigationActionPolicy;
import fr.vriege.beyondthestar.navigation.engine.actions.NavigationActionTarget;
import fr.vriege.beyondthestar.navigation.models.DrivenActionPrediction;
import fr.vriege.beyondthestar.navigation.models.DrivenActionPredictor;
import fr.vriege.beyondthestar.navigation.models.DrivenConfig;
import fr.vriege.beyondthestar.navigation.models.DrivenState;
import fr.vriege.beyondthestar.navigation.models.MotionControl;
import fr.vriege.beyondthestar.navigation.models.MotionEnvironment;
import fr.vriege.beyondthestar.navigation.models.MotionState;
import fr.vriege.beyondthestar.navigation.models.MotionStep;
import fr.vriege.beyondthestar.navigation.movement.MovementSupport;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConstraintStamp;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import java.util.List;
import java.util.concurrent.atomic.AtomicInteger;

final class JavaEngineDrivenTest {
    private JavaEngineDrivenTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    private static void composed(BeyondTheStars sdk, boolean reverse) {
        var start = new Vec3(reverse ? 9 : 1, 2, 2);
        var goal = new Vec3(reverse ? 1 : 9, 2, 2);
        long identity = NavigationActions.identifier("test.java-driven-transfer");
        var calls = new AtomicInteger();
        DrivenActionPredictor predictor = (context, previous, dt) -> {
            calls.incrementAndGet();
            var old = previous.motion().state();
            var next = new MotionState(
                    context.traversal().landing(),
                    old.forward(),
                    old.up(),
                    new Vec3(reverse ? -1 : 1, 0, 0),
                    Vec3.ZERO,
                    123,
                    3);
            return new DrivenActionPrediction(
                    new DrivenState(
                            new MotionStep(next, Vec3.ZERO, Vec3.ZERO, 0, 0, false),
                            previous.control(),
                            Vec3.ZERO,
                            MovementSupport.SUPPORTED),
                    true);
        };
        var environment = MotionEnvironment.defaults();
        var config =
                DrivenConfig.configure(c -> c.parking().environment(environment).actions(predictor));
        var schedule =
                MotionScheduleConfig.configure(c -> c.step(.03125f).steps(4096).hold(2));
        var recovery = ReservationRecoveryConfig.configure(
                c -> c.step(.03125f).steps(4096).points(10000).hold(2));
        var state = new DrivenState(
                new MotionStep(
                        new MotionState(start, new Vec3(reverse ? -1 : 1, 0, 0), Vec3.UP, Vec3.ZERO, Vec3.ZERO, 0, 0),
                        Vec3.ZERO,
                        Vec3.ZERO,
                        0,
                        0,
                        false),
                MotionControl.defaults(),
                Vec3.ZERO,
                MovementSupport.SUPPORTED);
        try (var engine = sdk.createNavigationEngine();
                var agent = engine.agent(c -> c.flight()
                        .actions(List.of(identity))
                        .radius(.25f)
                        .height(.5f)
                        .speed(2));
                var model = sdk.motionModels().groundVehicle();
                var table = sdk.reservations(c -> c.maximumPoints(10000))) {
            var left = engine.geometry()
                    .volume(
                            new TriangleMesh(new float[0]),
                            new Bounds3(Vec3.ZERO, new Vec3(4, 4, 4)),
                            v -> v.voxelSize(.5f));
            var right = engine.geometry()
                    .volume(
                            new TriangleMesh(new float[0]),
                            new Bounds3(new Vec3(6, 0, 0), new Vec3(10, 4, 4)),
                            v -> v.voxelSize(.5f));
            engine.connect(
                    left,
                    right,
                    link -> link.at(new Vec3(3, 2, 2), new Vec3(7, 2, 2))
                            .action(identity)
                            .bidirectional(true));
            engine.actions()
                    .register(
                            NavigationActionTarget.ACTION,
                            identity,
                            new NavigationActionPolicy(2, 10).withLandingSupport(true));
            agent.navigate(start, goal);
            var forecast = agent.drivenSchedule(model, state, config, schedule);
            check(forecast.status() == PathResultStatus.SUCCESS && calls.get() > 0, "Java full-body forecast");
            check(agent.pendingAction().isEmpty(), "full-body forecast isolates live action");
            table.advance(1, 0);
            agent.reservations(ReservationExecution.of(table, 1, 7).body(.25f, Vec3.ZERO));
            var group = List.of(new NavigationReservationObservation(agent, model, state, config));
            check(
                    engine.recoverReservations(table, group, recovery).status() == PathResultStatus.SUCCESS,
                    "full-body Java recovery");
            var throwing = DrivenConfig.configure(
                    c -> c.parking().environment(environment).actions((context, previous, dt) -> {
                        throw new IllegalStateException("full-body-worker-error");
                    }));
            try {
                engine.navigateFormation(
                        table,
                        List.of(new NavigationReservationObservation(agent, model, state, throwing)),
                        NavigationTransform.at(Vec3.ZERO),
                        c -> c.shape(FormationShape.CUSTOM),
                        List.of(new FormationSlot(1, goal, 1)),
                        c -> c.step(.03125f).steps(4096).points(10000).hold(2));
                throw new AssertionError("full-body worker exception lost");
            } catch (IllegalStateException expected) {
                check(
                        expected.getCause() != null
                                && expected.getCause().getMessage().equals("full-body-worker-error"),
                        "full-body worker cause retained");
            }
            check(
                    engine.replanReservations(table, group, recovery).status() == PathResultStatus.SUCCESS,
                    "failed callback does not poison next full-body call");
            for (int tick = 0; tick < forecast.steps(); ++tick) {
                table.advance(1, (double) tick * schedule.timeStep());
                var previous = state;
                var pending = agent.pendingAction();
                int beforeCalls = calls.get();
                var frame = agent.drive(model, state, schedule.timeStep(), config);
                check(frame.movement().movement().valid(), "Java composed frame");
                state = frame.movement().next();
                if (pending.isPresent() && agent.pendingAction().isEmpty()) {
                    check(calls.get() == beforeCalls, "Java acknowledgement does not call predictor");
                    check(
                            frame.movement().modelSteps() > 0
                                    && !state.motion()
                                            .state()
                                            .position()
                                            .equals(previous.motion().state().position()),
                            "Java acknowledgement integrates the moving body in the same tick");
                }
                check(
                        state.motion()
                                .state()
                                .position()
                                .equals(forecast.points().get(tick + 1).position()),
                        "Java composed exact replay");
            }
            check(agent.status().state() == NavigationEngineAgentState.SUCCEEDED, "Java composed arrival");
            check(state.equals(forecast.terminal()), "Java composed complete terminal state");
        }
    }

    private static void interrupted(BeyondTheStars sdk, boolean reverse) {
        interrupted(sdk, reverse, false);
    }

    private static void interrupted(BeyondTheStars sdk, boolean reverse, boolean catalog) {
        float direction = reverse ? -1 : 1;
        float dt = .03125f;
        var start = new Vec3(reverse ? 9 : 1, 2, 2);
        var goal = new Vec3(reverse ? 1 : 9, 2, 2);
        long identity = NavigationActions.identifier("test.java-driven-interruption");
        var brakingCalls = new AtomicInteger();
        DrivenActionPredictor predictor = (context, previous, step) -> {
            var old = previous.motion().state();
            float speed = old.linearVelocity().x() * direction;
            boolean braking = context.brakingRequested();
            if (braking) brakingCalls.incrementAndGet();
            float velocity = braking ? Math.max(0, speed - 4 * step) : Math.min(2, speed + 4 * step);
            float x = old.position().x() + direction * (speed + velocity) * .5f * step;
            boolean complete =
                    !braking && direction * (x - context.traversal().landing().x()) >= 0;
            var acceleration = velocity == speed ? Vec3.ZERO : new Vec3(direction * (velocity - speed) / step, 0, 0);
            var next = new MotionState(
                    new Vec3(complete ? context.traversal().landing().x() : x, 2, 2),
                    old.forward(),
                    old.up(),
                    new Vec3(direction * velocity, 0, 0),
                    Vec3.ZERO,
                    123,
                    3);
            var state = new DrivenState(
                    new MotionStep(next, acceleration, Vec3.ZERO, 0, 0, false),
                    new MotionControl(0, braking ? 1 : 0, 0, 0, 0, 0, 0),
                    acceleration,
                    (reverse ? x <= 3.75f : x >= 6.25f) ? MovementSupport.SUPPORTED : MovementSupport.UNSUPPORTED);
            return new DrivenActionPrediction(
                    state, complete, braking && velocity == 0 && acceleration.equals(Vec3.ZERO));
        };
        var config = DrivenConfig.configure(c -> c.parking().actions(predictor));
        var recovery = ReservationRecoveryConfig.configure(c -> {
            c.step(dt).steps(4096).points(10000).hold(2);
            if (catalog) c.cbs();
        });
        var routes = fr.vriege.beyondthestar.navigation.coordination.ReservationRouteCatalogConfig.configure(
                c -> c.routes(2));
        var stopping = ReservationRecoveryConfig.configure(
                c -> c.step(dt).steps(4096).points(10000).hold(2).brake(true));
        var state = new DrivenState(
                new MotionStep(
                        new MotionState(start, new Vec3(direction, 0, 0), Vec3.UP, Vec3.ZERO, Vec3.ZERO, 0, 0),
                        Vec3.ZERO,
                        Vec3.ZERO,
                        0,
                        0,
                        false),
                MotionControl.defaults(),
                Vec3.ZERO,
                MovementSupport.SUPPORTED);
        try (var engine = sdk.createNavigationEngine();
                var agent = engine.agent(c -> c.flight()
                        .actions(List.of(identity))
                        .radius(.25f)
                        .height(.5f)
                        .speed(2));
                var model = sdk.motionModels().groundVehicle();
                var table = sdk.reservations(c -> c.maximumPoints(10000))) {
            var left = engine.geometry()
                    .volume(
                            new TriangleMesh(new float[0]),
                            new Bounds3(Vec3.ZERO, new Vec3(4, 4, 4)),
                            v -> v.voxelSize(.5f));
            var right = engine.geometry()
                    .volume(
                            new TriangleMesh(new float[0]),
                            new Bounds3(new Vec3(6, 0, 0), new Vec3(10, 4, 4)),
                            v -> v.voxelSize(.5f));
            engine.connect(
                    left,
                    right,
                    link -> link.at(new Vec3(3, 2, 2), new Vec3(7, 2, 2))
                            .action(identity)
                            .bidirectional(true));
            engine.actions()
                    .register(
                            NavigationActionTarget.ACTION,
                            identity,
                            new NavigationActionPolicy(1, 10).withLandingSupport(true));
            if (!catalog) agent.navigate(start, goal);
            table.advance(1, 0);
            agent.reservations(ReservationExecution.of(table, 1, 7).body(.25f, Vec3.ZERO));
            var observation = List.of(new NavigationReservationObservation(agent, model, state, config));
            var admission = catalog
                    ? engine.navigateReservationCatalog(table, observation, List.of(goal), routes, recovery)
                            .recovery()
                    : engine.recoverReservations(table, observation, recovery);
            check(admission.status() == PathResultStatus.SUCCESS, "Java interruption initial full-state admission");
            int tick = 0;
            for (; tick < 4096; ++tick) {
                if (agent.pendingAction().isPresent()
                        && (reverse
                                ? state.motion().state().position().x() <= 4
                                : state.motion().state().position().x() >= 6)) break;
                var frame = agent.drive(model, state, dt, config);
                check(frame.movement().movement().valid(), "Java interruption approach");
                state = frame.movement().next();
                table.advance(1, (double) (tick + 1) * dt);
            }
            var pending = agent.pendingAction().orElseThrow();
            check(!pending.brakingRequested(), "Java initial action intent");
            check(
                    engine.recoverReservations(
                                            table,
                                            List.of(new NavigationReservationObservation(agent, model, state, config)),
                                            stopping)
                                    .status()
                            == PathResultStatus.SUCCESS,
                    "Java interruption reservation");
            check(agent.pendingAction().orElseThrow().brakingRequested(), "Java pending braking intent");
            var forecast = agent.drivenSchedule(
                    model,
                    state,
                    config,
                    MotionScheduleConfig.configure(
                            c -> c.step(dt).steps(4096).hold(2).brake(true)));
            check(forecast.status() == PathResultStatus.SUCCESS && brakingCalls.get() > 0, "Java interrupted forecast");
            for (int i = 0; i < forecast.steps(); ++i) {
                var frame = agent.drive(model, state, dt, config);
                check(frame.movement().movement().valid(), "Java interrupted frame");
                state = frame.movement().next();
                check(
                        state.motion()
                                .state()
                                .position()
                                .equals(forecast.points().get(i + 1).position()),
                        "Java interrupted exact replay");
                table.advance(1, (double) ++tick * dt);
            }
            check(
                    agent.status().state() == NavigationEngineAgentState.CANCELLED
                            && agent.pendingAction().isEmpty(),
                    "Java interruption is not arrival");
            check(
                    state.equals(forecast.terminal()) && state.motion().state().gear() == 3,
                    "Java interruption retains full body");
            check(
                    reverse
                            ? state.motion().state().position().x() > 3
                            : state.motion().state().position().x() < 7,
                    "Java interruption before landing");
            observation = List.of(new NavigationReservationObservation(agent, model, state, config));
            var replanned = catalog
                    ? engine.replanReservationCatalog(table, observation, routes, recovery)
                            .recovery()
                    : engine.replanReservations(table, observation, recovery);
            check(
                    replanned.status() == PathResultStatus.SUCCESS,
                    "Java replan after full-state interruption reverse=" + reverse + " catalog=" + catalog + " result="
                            + replanned + " body=" + state);
            for (int i = 0; i < 4096 && agent.status().state() != NavigationEngineAgentState.SUCCEEDED; ++i) {
                var frame = agent.drive(model, state, dt, config);
                check(frame.movement().movement().valid(), "Java resumed frame");
                state = frame.movement().next();
                table.advance(1, (double) ++tick * dt);
            }
            check(agent.status().state() == NavigationEngineAgentState.SUCCEEDED, "Java arrival after interruption");
        }
    }

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        composed(sdk, false);
        composed(sdk, true);
        interrupted(sdk, false);
        interrupted(sdk, true);
        interrupted(sdk, false, true);
        interrupted(sdk, true, true);
        JavaCompositeTrafficTest.run(sdk);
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

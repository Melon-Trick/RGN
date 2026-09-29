package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.NavigationActions;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.coordination.CongestionScope;
import fr.vriege.beyondthestar.navigation.coordination.MotionSchedule;
import fr.vriege.beyondthestar.navigation.coordination.TimedPoint;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineAgentState;
import fr.vriege.beyondthestar.navigation.engine.TrafficConfig;
import fr.vriege.beyondthestar.navigation.engine.TrafficDecision;
import fr.vriege.beyondthestar.navigation.engine.TrafficForecast;
import fr.vriege.beyondthestar.navigation.engine.actions.NavigationActionPolicy;
import fr.vriege.beyondthestar.navigation.engine.actions.NavigationActionTarget;
import fr.vriege.beyondthestar.navigation.models.DrivenActionPrediction;
import fr.vriege.beyondthestar.navigation.models.DrivenConfig;
import fr.vriege.beyondthestar.navigation.models.DrivenState;
import fr.vriege.beyondthestar.navigation.models.MotionControl;
import fr.vriege.beyondthestar.navigation.models.MotionState;
import fr.vriege.beyondthestar.navigation.models.MotionStep;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.navigation.movement.MovementSupport;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import fr.vriege.beyondthestar.navigation.query.RetainedQueryPolicy;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConstraintStamp;
import fr.vriege.beyondthestar.runtime.ExecutionControl;
import java.util.List;

final class JavaCompositeTrafficTest {
    private JavaCompositeTrafficTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    static void run(BeyondTheStars sdk) {
        forecasts(sdk);
        replay(sdk, false);
        replay(sdk, true);
    }

    private static void forecasts(BeyondTheStars sdk) {
        var goal = new Vec3(10, 0, 0);
        var stamp = new TrajectoryConstraintStamp(NavigationDomains.VOLUME, 7, 1);
        var terminal = MovementState.stationaryAt(goal);
        var old = new MotionSchedule(
                PathResultStatus.SUCCESS,
                List.of(new TimedPoint(Vec3.ZERO, 0), new TimedPoint(goal, 10), new TimedPoint(goal, 11)),
                terminal,
                10);
        var alternative = new MotionSchedule(
                PathResultStatus.SUCCESS,
                List.of(new TimedPoint(Vec3.ZERO, 0), new TimedPoint(goal, 5), new TimedPoint(goal, 6)),
                terminal,
                5);
        var current = new TrafficForecast(old, List.of(stamp, stamp), 2, goal);
        var candidate = new TrafficForecast(alternative, List.of(stamp, stamp), 2, goal);
        var config = TrafficConfig.configure(
                c -> c.minimumGainSeconds(1).minimumGainRatio(.1).maximumForecastSteps(10));
        RetainedQueryPolicy captured;
        try (var traffic = sdk.congestion(c -> {})) {
            traffic.advance(stamp, 0);
            captured = traffic.capture();
        }
        try (var policy = captured;
                var cancelled = sdk.cancellationToken();
                var tiny = sdk.retainedMemoryBudget(1)) {
            var result = policy.compareTrafficForecasts(current, candidate, config);
            check(
                    result.decision() == TrafficDecision.REPLACED
                            && result.currentSeconds() == 10
                            && result.candidateSeconds() == 5
                            && result.forecastSteps() == 15,
                    "Java shared pure individual forecast score after source close");
            check(
                    policy.compareTrafficForecasts(
                                            current,
                                            candidate,
                                            config,
                                            ExecutionControl.defaults().memory(tiny))
                                    .status()
                            == PathResultStatus.BUDGET_EXCEEDED,
                    "Java forecast conversion obeys shared memory admission");
            cancelled.cancel();
            check(
                    policy.compareTrafficForecasts(
                                            current,
                                            candidate,
                                            config,
                                            ExecutionControl.defaults().cancellation(cancelled))
                                    .status()
                            == PathResultStatus.CANCELLED,
                    "Java pure comparator cancellation");
            var changedGoal = new TrafficForecast(alternative, List.of(stamp, stamp), 2, new Vec3(11, 0, 0));
            check(
                    policy.compareTrafficForecasts(current, changedGoal, config).status()
                            == PathResultStatus.INVALID_REQUEST,
                    "Java distinct goal refused");
        }
    }

    private static void replay(BeyondTheStars sdk, boolean reverse) {
        float dt = .03125f;
        float direction = reverse ? -1 : 1;
        var start = new Vec3(reverse ? 17 : -7, 1, 2);
        var goal = new Vec3(reverse ? -7 : 17, 1, 2);
        long identity = NavigationActions.identifier("test.java-composite-traffic");
        var config = DrivenConfig.configure(c -> c.parking().actions((context, previous, step) -> {
            var old = previous.motion().state();
            var landing = context.traversal().landing();
            var takeoff = context.traversal().takeoff();
            float t = Math.min(2.5f, context.elapsedSeconds() + step);
            boolean landed = t == 2.5f;
            float speed = t < .5f ? 4 * t : t < 2 ? 2 : 4 * (2.5f - t);
            float distance = t < .5f ? 2 * t * t : t < 2 ? .5f + 2 * (t - .5f) : 4 - 2 * (2.5f - t) * (2.5f - t);
            float targetAngle = (float) Math.atan2(1 - landing.y(), direction * 10);
            float oldAngle = (float) Math.atan2(old.forward().y(), old.forward().x());
            float error = (float) Math.atan2(Math.sin(targetAngle - oldAngle), Math.cos(targetAngle - oldAngle));
            float turn = Math.clamp(error / step, -1, 1);
            float angle = oldAngle + turn * step;
            var angular = new Vec3(0, 0, landed ? 0 : turn);
            var acceleration = new Vec3(direction * (t < .5f ? 4 : t < 2 ? 0 : landed ? 0 : -4), 0, 0);
            var state = new MotionState(
                    landed ? landing : new Vec3(takeoff.x() + direction * distance, takeoff.y(), takeoff.z()),
                    new Vec3((float) Math.cos(angle), (float) Math.sin(angle), 0),
                    old.up(),
                    new Vec3(direction * speed, 0, 0),
                    angular,
                    123,
                    3);
            return new DrivenActionPrediction(
                    new DrivenState(
                            new MotionStep(
                                    state,
                                    acceleration,
                                    new Vec3(
                                            0,
                                            0,
                                            (angular.z() - old.angularVelocity().z()) / step),
                                    0,
                                    0,
                                    false),
                            previous.control(),
                            acceleration,
                            landed ? MovementSupport.SUPPORTED : MovementSupport.UNSUPPORTED),
                    landed);
        }));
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
                        .speed(2)
                        .traffic(t -> t.enabled(true)
                                .intervalSeconds(dt)
                                .cooldownSeconds(20)
                                .minimumGainSeconds(.1)
                                .minimumGainRatio(.01)
                                .forecastTimeStep(dt)
                                .maximumForecastSteps(4096)));
                var model = sdk.motionModels().groundVehicle();
                var traffic = sdk.congestion(c -> c.scope(CongestionScope.WORLD)
                        .blendFactor(1)
                        .deadband(0)
                        .maximumPenalty(100))) {
            var left = engine.geometry()
                    .volume(
                            new TriangleMesh(new float[0]),
                            new Bounds3(new Vec3(-10, -4, 0), new Vec3(4, 8, 4)),
                            v -> v.voxelSize(.5f));
            var right = engine.geometry()
                    .volume(
                            new TriangleMesh(new float[0]),
                            new Bounds3(new Vec3(6, -4, 0), new Vec3(20, 8, 4)),
                            v -> v.voxelSize(.5f));
            for (float y : new float[] {1, 3})
                engine.connect(
                        left,
                        right,
                        l -> l.at(new Vec3(3, y, 2), new Vec3(7, y, 2))
                                .action(identity)
                                .traversalCost(y)
                                .bidirectional(true));
            engine.actions()
                    .register(
                            NavigationActionTarget.ACTION,
                            identity,
                            new NavigationActionPolicy(1, 10).withLandingSupport(true));
            traffic.advance(new TrajectoryConstraintStamp(NavigationDomains.VOLUME, 91, 1), 0);
            engine.congestion(traffic);
            agent.navigate(start, goal);
            traffic.observe(1, new Bounds3(new Vec3(2.75f, .5f, 1), new Vec3(7.25f, 1.5f, 3)), 30);
            var request = agent.status().requestId();
            var first = agent.drive(model, state, dt, config);
            check(first.movement().movement().valid(), "Java composite traffic first movement");
            state = first.movement().next();
            var compared = agent.trafficStatus();
            check(
                    compared.decision() == TrafficDecision.REPLACED
                            && compared.candidateSeconds() < compared.currentSeconds(),
                    "Java composite native traffic score");
            check(agent.status().requestId() == request, "Java traffic retains request identity");
            agent.traffic(TrafficConfig.defaults());
            boolean actionSeen = false;
            for (int i = 0; i < 4096 && agent.status().state() != NavigationEngineAgentState.SUCCEEDED; ++i) {
                var pending = agent.pendingAction();
                if (pending.isPresent()) {
                    actionSeen = true;
                    check(pending.get().traversal().takeoff().y() == 3, "Java alternate physical action selected");
                }
                var frame = agent.drive(model, state, dt, config);
                check(frame.movement().movement().valid(), "Java composite traffic replay");
                state = frame.movement().next();
            }
            check(
                    actionSeen && agent.status().state() == NavigationEngineAgentState.SUCCEEDED,
                    "Java alternate action physical arrival");
        }
    }
}

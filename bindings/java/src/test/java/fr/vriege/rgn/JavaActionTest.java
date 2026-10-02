package fr.vriege.rgn;

import fr.vriege.rgn.geometry.NavigationTransform;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.AgentProfile;
import fr.vriege.rgn.navigation.NavigationDomains;
import fr.vriege.rgn.navigation.coordination.CongestionScope;
import fr.vriege.rgn.navigation.coordination.FormationShape;
import fr.vriege.rgn.navigation.coordination.FormationSlot;
import fr.vriege.rgn.navigation.coordination.ReservationExecution;
import fr.vriege.rgn.navigation.coordination.ReservationStatus;
import fr.vriege.rgn.navigation.coordination.TimedPoint;
import fr.vriege.rgn.navigation.engine.NavigationEngine;
import fr.vriege.rgn.navigation.engine.NavigationEngineAgent;
import fr.vriege.rgn.navigation.engine.NavigationEngineAgentState;
import fr.vriege.rgn.navigation.engine.NavigationReservationObservation;
import fr.vriege.rgn.navigation.engine.TrafficDecision;
import fr.vriege.rgn.navigation.engine.actions.ActionPrediction;
import fr.vriege.rgn.navigation.engine.actions.NavigationActionOutcome;
import fr.vriege.rgn.navigation.engine.actions.NavigationActionPolicy;
import fr.vriege.rgn.navigation.engine.actions.NavigationActionTarget;
import fr.vriege.rgn.navigation.engine.actions.PendingNavigationAction;
import fr.vriege.rgn.navigation.movement.MovementControllerConfig;
import fr.vriege.rgn.navigation.movement.MovementState;
import fr.vriege.rgn.navigation.movement.MovementSupport;
import fr.vriege.rgn.navigation.query.PathResultStatus;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraintStamp;
import fr.vriege.rgn.runtime.NativeException;
import fr.vriege.rgn.runtime.NativeStatus;
import java.util.List;

/** Simulated host observations, not Minecraft movement. Exercises the actual native protocol. */
final class JavaActionTest {
    private JavaActionTest() {}

    static void exercise(
            RGN sdk,
            NavigationEngine engine,
            NavigationEngineAgent agent,
            NavigationActionTarget target,
            long identity,
            Vec3 start) {
        engine.actions().register(target, identity, new NavigationActionPolicy(1, 3).withLandingSupport(true));
        rejected(() -> engine.actions().register(target, identity, NavigationActionPolicy.DEFAULT));
        require(agent.pendingAction().isEmpty(), "poll before action entry must be empty");
        try (var table = sdk.reservations(c -> c.maximumPoints(8192))) {
            require(table.advance(1, 0) == ReservationStatus.SUCCESS, "candidate clock");
            agent.reservations(ReservationExecution.of(table, 1, 909).body(1, Vec3.ZERO));
            var initial =
                    new MovementState(start, Vec3.ZERO, Vec3.ZERO, Vec3.FORWARD, Vec3.UP, MovementSupport.SUPPORTED);
            var member = new NavigationReservationObservation(agent, initial)
                    .prediction((context, state, dt) -> new ActionPrediction(
                            new MovementState(
                                    context.traversal().landing(),
                                    Vec3.ZERO,
                                    Vec3.ZERO,
                                    Vec3.FORWARD,
                                    Vec3.UP,
                                    MovementSupport.SUPPORTED),
                            true));
            rejected(() -> agent.braking(true));
            var stop = engine.recoverReservations(
                    table, List.of(member), c -> c.brake(true).steps(4096));
            require(stop.status() == PathResultStatus.SUCCESS, "Java reserved composite stop");
            var candidate = engine.replanReservations(table, List.of(member), c -> c.steps(4096));
            require(candidate.status() == PathResultStatus.SUCCESS, "Java candidate action route admitted");
            require(agent.pendingAction().isEmpty(), "candidate prediction never starts live action");
            var goal = agent.status().destination();
            require(
                    engine.navigateReservations(table, List.of(member), List.of(goal), c -> c.steps(4096))
                                    .status()
                            == PathResultStatus.SUCCESS,
                    "Java explicit destination array follows composite admission");
            // Formation places are physical targets. Ground may project a requested destination
            // onto its captured surface; use the native route endpoint rather than composing
            // projection error with the controller's arrival tolerance.
            Vec3 slotGoal;
            try (var plan = agent.motionPlan();
                    var path = plan.sourcePath()) {
                slotGoal = path.point(path.pointCount() - 1).position();
            }
            var formed = engine.navigateFormation(
                    table,
                    List.of(member),
                    NavigationTransform.at(Vec3.ZERO),
                    c -> c.shape(FormationShape.CUSTOM),
                    List.of(new FormationSlot(1, slotGoal, 2)),
                    c -> c.steps(4096));
            require(
                    formed.placement().info().status() == PathResultStatus.SUCCESS
                            && formed.admission().status() == PathResultStatus.SUCCESS,
                    "Java formation admits native composite route: placement="
                            + formed.placement().info() + " admission=" + formed.admission());
            var before = agent.status().requestId();
            try {
                engine.navigateFormation(
                        table,
                        List.of(member.prediction((context, state, dt) -> {
                            throw new IllegalStateException("formation-worker-prediction");
                        })),
                        NavigationTransform.at(Vec3.ZERO),
                        c -> c.shape(FormationShape.CUSTOM),
                        List.of(new FormationSlot(1, slotGoal, 2)),
                        c -> c.steps(4096));
                throw new AssertionError("formation callback exception lost");
            } catch (IllegalStateException expected) {
                require(
                        expected.getCause() != null
                                && expected.getCause().getMessage().equals("formation-worker-prediction"),
                        "formation preserves callback exception");
            }
            require(agent.status().requestId() == before, "refused formation keeps live request");
            try (var traffic = sdk.congestion(c -> c.scope(CongestionScope.WORLD))) {
                traffic.advance(new TrajectoryConstraintStamp(NavigationDomains.VOLUME, 91, 1), 0);
                engine.congestion(traffic);
                var comparison = engine.reconsiderReservations(
                        table,
                        List.of(member),
                        c -> c.maximumForecastSteps(4096).forecastTimeStep(.03125F),
                        c -> c.steps(4096).step(.03125F));
                require(
                        comparison.traffic().status() == PathResultStatus.SUCCESS
                                && comparison.traffic().decision() == TrafficDecision.RETAINED,
                        "Java action traffic comparison retains equal executable futures");
                engine.congestion(null);
            }
            agent.withoutReservations();
        }
        agent.braking(true);
        var held = agent.update(
                new MovementState(start, Vec3.ZERO, Vec3.ZERO, Vec3.FORWARD, Vec3.UP, MovementSupport.SUPPORTED),
                .03125F);
        require(
                held.movement().desiredVelocity().equals(Vec3.ZERO)
                        && agent.pendingAction().isEmpty(),
                "Java braking retains route before action");
        agent.braking(false);
        Vec3 position = start;
        PendingNavigationAction retained = null;
        for (int iteration = 0; iteration < 100; ++iteration) {
            var frame = agent.update(
                    new MovementState(position, Vec3.ZERO, Vec3.ZERO, Vec3.FORWARD, Vec3.UP, MovementSupport.SUPPORTED),
                    0.1F);
            var pending = agent.pendingAction();
            if (pending.isPresent()) {
                var action = pending.orElseThrow();
                retained = action;
                try (var plan = agent.motionPlan()) {
                    require(
                            action.traversal()
                                    .equals(plan.departure(action.segmentIndex())
                                            .orElseThrow()),
                            "active request must equal the complete planned departure, including guide points");
                }
                require(
                        action.requestId() == frame.requestId()
                                && action.timeoutSeconds() == 3
                                && action.requireLandingSupport(),
                        "request identity and registration policy must survive the ABI");
                require(agent.pendingAction().orElseThrow().equals(action), "poll must not advance time");
                try (var foreignEngine = RGN.loadDefault().createNavigationEngine();
                        var foreignAgent = foreignEngine.createAgent(
                                AgentProfile.defaults(), MovementControllerConfig.defaults())) {
                    try {
                        foreignAgent.completeAction(action, NavigationActionOutcome.SUCCEEDED);
                        throw new AssertionError("cross-engine action accepted");
                    } catch (IllegalArgumentException expected) {
                        require(action.agent() == agent, "request must retain its originating Java owner");
                    }
                }
                try (var playback = agent.snapshotPlayback();
                        var other = agent.snapshotPlayback()) {
                    var preview = playback.pendingAction().orElseThrow();
                    require(
                            preview.traversal().equals(action.traversal())
                                    && preview.elapsedSeconds() == action.elapsedSeconds(),
                            "snapshot retains the current action and clock");
                    try (var plan = playback.motionPlan()) {
                        require(
                                plan.departure(preview.segmentIndex())
                                        .orElseThrow()
                                        .equals(preview.traversal()),
                                "playback plan retains action payload");
                    }
                    try {
                        other.completeAction(preview, NavigationActionOutcome.SUCCEEDED);
                        throw new AssertionError("foreign playback acknowledgement accepted");
                    } catch (IllegalArgumentException expected) {
                        /* ownership guard */
                    }
                    var observation = new MovementState(
                            action.traversal().landing(),
                            Vec3.ZERO,
                            Vec3.ZERO,
                            Vec3.FORWARD,
                            Vec3.UP,
                            MovementSupport.SUPPORTED);
                    var forecast = playback.schedule(
                            observation, c -> c.step(.03125F).steps(4096).hold(1), (context, previous, dt) -> {
                                require(
                                        context.traversal().equals(preview.traversal()),
                                        "prediction retains action payload");
                                return new ActionPrediction(observation, true);
                            });
                    require(
                            forecast.status() == PathResultStatus.SUCCESS
                                    && !forecast.points().isEmpty(),
                            "native composite forecast through Java predictor");
                    var stopped = playback.schedule(
                            observation,
                            c -> c.brake(true).steps(4096),
                            (context, previous, dt) -> new ActionPrediction(observation, true));
                    require(
                            stopped.status() == PathResultStatus.SUCCESS
                                    && stopped.terminal().position().equals(observation.position()),
                            "Java engaged action reaches support before stopping");
                    require(playback.pendingAction().orElseThrow().equals(preview), "forecast preserves action clock");
                    require(
                            playback.schedule(observation, c -> c.steps(1), null)
                                            .status()
                                    == PathResultStatus.INVALID_REQUEST,
                            "missing host physics is explicit");
                    try {
                        playback.schedule(observation, c -> c.steps(10), (context, previous, dt) -> {
                            throw new IllegalArgumentException("prediction sentinel");
                        });
                        throw new AssertionError("host exception swallowed");
                    } catch (IllegalStateException expected) {
                        require(
                                expected.getCause() instanceof IllegalArgumentException,
                                "prediction exception crosses upcall safely");
                    }
                    rejected(() -> playback.update(observation, Float.NaN));
                    require(
                            playback.pendingAction().orElseThrow().equals(preview),
                            "invalid tick leaves capture unchanged");
                    playback.completeAction(preview, NavigationActionOutcome.SUCCEEDED);
                    rejected(() -> playback.completeAction(preview, NavigationActionOutcome.SUCCEEDED));
                    var predicted = playback.update(observation, 0.1F);
                    require(predicted.state() != NavigationEngineAgentState.FAILED, "isolated landing accepted");
                    require(
                            agent.pendingAction().orElseThrow().equals(action),
                            "preview must not acknowledge or tick live agent");
                    require(
                            other.pendingAction().orElseThrow().elapsedSeconds() == action.elapsedSeconds(),
                            "captures have independent clocks");
                }
                try (var table = sdk.reservations(c -> c.maximumPoints(4096));
                        var parked = engine.createAgent(AgentProfile.defaults(), MovementControllerConfig.defaults())) {
                    var observed = new MovementState(position, Vec3.ZERO, Vec3.ZERO, Vec3.FORWARD, Vec3.UP);
                    require(table.advance(1, 0) == ReservationStatus.SUCCESS, "action clock");
                    require(
                            table.reserve(1, 777, 2, List.of(new TimedPoint(position, 0), new TimedPoint(position, 2)))
                                            .status()
                                    == ReservationStatus.SUCCESS,
                            "action occupancy");
                    agent.reservations(ReservationExecution.of(table, 1, 777).body(1, Vec3.ZERO));
                    parked.reservations(ReservationExecution.of(table, 1, 778).body(1, Vec3.ZERO));
                    require(!agent.update(observed, .1F).movement().valid(), "reserved action needs proposal");
                    require(
                            agent.pendingAction().orElseThrow().equals(action),
                            "ordinary update preserves action clock");
                    var outside = new MovementState(
                            new Vec3(position.x(), position.y() + 100, position.z()),
                            Vec3.ZERO,
                            Vec3.ZERO,
                            Vec3.FORWARD,
                            Vec3.UP);
                    require(
                            !agent.updateAction(action, observed, outside, .1F)
                                    .movement()
                                    .valid(),
                            "out-of-schedule proposal refused");
                    require(agent.pendingAction().orElseThrow().equals(action), "refusal preserves native action");
                    require(
                            agent.updateAction(action, observed, observed, .1F)
                                    .movement()
                                    .valid(),
                            "scheduled proposal admitted");
                    require(
                            agent.pendingAction().orElseThrow().elapsedSeconds() > action.elapsedSeconds(),
                            "accepted proposal advances native clock");
                    var unchanged = agent.pendingAction().orElseThrow();
                    var landing = new MovementState(
                            action.traversal().landing(),
                            Vec3.ZERO,
                            Vec3.ZERO,
                            Vec3.FORWARD,
                            Vec3.UP,
                            MovementSupport.SUPPORTED);
                    var failedPrediction = new NavigationReservationObservation(agent, observed)
                            .prediction((context, previous, dt) -> {
                                throw new IllegalArgumentException("group sentinel");
                            });
                    try {
                        engine.recoverReservations(table, List.of(failedPrediction), c -> c.steps(4096));
                        throw new AssertionError("group callback exception swallowed");
                    } catch (IllegalStateException expected) {
                        require(
                                expected.getCause() instanceof IllegalArgumentException,
                                "group exception crosses upcall");
                    }
                    require(agent.pendingAction().orElseThrow().equals(unchanged), "failed recovery preserves action");
                    var recovery = new NavigationReservationObservation(agent, observed)
                            .prediction((context, previous, dt) -> {
                                require(
                                        context.traversal().equals(action.traversal()),
                                        "recovery retains action payload");
                                return new ActionPrediction(landing, true);
                            });
                    var recovered = engine.recoverReservations(
                            table,
                            List.of(recovery, new NavigationReservationObservation(parked, outside)),
                            c -> c.steps(4096));
                    require(
                            recovered.status() == PathResultStatus.SUCCESS,
                            "Java action recovery publishes native schedule");
                    require(
                            agent.pendingAction().orElseThrow().equals(unchanged),
                            "successful recovery preserves action clock");
                    require(
                            engine.replanReservations(table, List.of(recovery), c -> c.steps(4096))
                                            .status()
                                    == PathResultStatus.INVALID_REQUEST,
                            "running action cannot be replaced by replan");
                    agent.withoutReservations();
                }
                rejected(() -> engine.actions().unregister(target, identity));
                var forged = new PendingNavigationAction(
                        agent,
                        action.executionId(),
                        action.requestId() + 1,
                        action.segmentIndex(),
                        action.elapsedSeconds(),
                        action.timeoutSeconds(),
                        action.traversal(),
                        action.requireLandingSupport());
                rejected(() -> agent.completeAction(forged, NavigationActionOutcome.SUCCEEDED));
                agent.completeAction(action, NavigationActionOutcome.SUCCEEDED);
                rejected(() -> agent.completeAction(action, NavigationActionOutcome.SUCCEEDED));
                require(
                        agent.status().state() == NavigationEngineAgentState.TRAVERSING,
                        "acknowledgement must not consume a stale observation or advance the follower");
                position = action.traversal().landing();
            } else if (frame.state() == NavigationEngineAgentState.SUCCEEDED) {
                require(retained != null, "route must actually execute an action");
                var stale = retained;
                rejected(() -> agent.completeAction(stale, NavigationActionOutcome.SUCCEEDED));
                engine.actions().unregister(target, identity);
                return;
            } else {
                require(
                        frame.state() != NavigationEngineAgentState.FAILED,
                        "native action route failed: " + agent.status());
                if (frame.movement().valid()) position = frame.movement().target();
            }
        }
        throw new AssertionError("native action route did not terminate");
    }

    private static void rejected(Runnable operation) {
        try {
            operation.run();
            throw new AssertionError("invalid action operation accepted");
        } catch (NativeException expected) {
            require(expected.status() == NativeStatus.INVALID_ARGUMENT, "explicit rejection status");
        }
    }

    private static void require(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}

package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.NavigationTransform;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.AgentProfile;
import fr.vriege.rgn.navigation.NavigationDomains;
import fr.vriege.rgn.navigation.coordination.CongestionObservation;
import fr.vriege.rgn.navigation.coordination.CongestionScope;
import fr.vriege.rgn.navigation.coordination.FormationConfig;
import fr.vriege.rgn.navigation.coordination.FormationShape;
import fr.vriege.rgn.navigation.coordination.FormationSlot;
import fr.vriege.rgn.navigation.coordination.ReservationExecution;
import fr.vriege.rgn.navigation.coordination.ReservationRecoveryConfig;
import fr.vriege.rgn.navigation.coordination.ReservationRequest;
import fr.vriege.rgn.navigation.coordination.ReservationRouteAlgorithm;
import fr.vriege.rgn.navigation.coordination.ReservationRouteCatalogConfig;
import fr.vriege.rgn.navigation.coordination.ReservationStatus;
import fr.vriege.rgn.navigation.coordination.TimedPoint;
import fr.vriege.rgn.navigation.engine.NavigationEngineAgent;
import fr.vriege.rgn.navigation.engine.NavigationEngineAgentState;
import fr.vriege.rgn.navigation.engine.NavigationEngineConfig;
import fr.vriege.rgn.navigation.engine.NavigationReservationObservation;
import fr.vriege.rgn.navigation.engine.TrafficConfig;
import fr.vriege.rgn.navigation.engine.TrafficDecision;
import fr.vriege.rgn.navigation.movement.MovementCommand;
import fr.vriege.rgn.navigation.movement.MovementControllerConfig;
import fr.vriege.rgn.navigation.movement.MovementState;
import fr.vriege.rgn.navigation.query.PathQuery;
import fr.vriege.rgn.navigation.query.PathResultStatus;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraintStamp;
import fr.vriege.rgn.navigation.world.VolumeConfig;
import fr.vriege.rgn.runtime.NativeException;
import fr.vriege.rgn.runtime.NativeStatus;
import java.time.Duration;
import java.util.Collections;
import java.util.List;
import java.util.concurrent.atomic.AtomicReference;

final class JavaCoordinationTest {
    private JavaCoordinationTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    private static float routeCost(NavigationEngineAgent agent) {
        try (var route = agent.route()) {
            return route.info().cost();
        }
    }

    private static void engineCongestion(RGN sdk, Bounds3 bounds) {
        try (var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1));
                var engine = sdk.createNavigationEngine(NavigationEngineConfig.defaults());
                var agent = engine.createAgent(
                        AgentProfile.defaults().withDomains(List.of(NavigationDomains.VOLUME)),
                        MovementControllerConfig.defaults())) {
            engine.addVolume(volume);
            var start = new Vec3(-2, -1, 0);
            var goal = new Vec3(2, 1, 0);
            agent.navigate(start, goal);
            float baseline = routeCost(agent);
            try (var traffic = sdk.congestion(
                    s -> s.scope(CongestionScope.WORLD).blendFactor(1).expirySeconds(2))) {
                try {
                    engine.congestion(traffic);
                    throw new AssertionError("uninitialized source accepted");
                } catch (NativeException expected) {
                    check(expected.status() == NativeStatus.INVALID_ARGUMENT, "attachment refusal");
                }
                var stamp = new TrajectoryConstraintStamp(NavigationDomains.VOLUME, 51, 1);
                engine.collectCongestion(traffic, stamp, 0, 1, 2);
                check(traffic.observations().size() == 1, "native Engine body collection");
                check(traffic.observations().getFirst().pressure() == 2, "native collection pressure");
                var body = traffic.observations().getFirst();
                try {
                    traffic.collect(stamp, 0, List.of(body, body));
                    throw new AssertionError("duplicate traffic frame accepted");
                } catch (NativeException expected) {
                    check(expected.status() == NativeStatus.INVALID_ARGUMENT, "atomic duplicate rejection");
                }
                check(traffic.observations().size() == 1, "rejected collection preserved body");
                traffic.collect(stamp, 0, List.of(new CongestionObservation(1, bounds, 2, 0)));
                traffic.collect(stamp, 0, List.of());
                check(traffic.observations().isEmpty(), "complete empty frame clears missing agents");
                traffic.advance(stamp, 0);
                traffic.observe(1, bounds, 2);
                check(engine.congestion(traffic) == engine, "fluent attachment");
                agent.navigate(start, goal);
                float busy = routeCost(agent);
                check(busy > 2 * baseline, "C/Java automatic query capture");
                for (var complete : List.of(
                        PathQuery.between(start, goal).withPartialResults(false),
                        PathQuery.between(goal, start).withPartialResults(false))) {
                    check(
                            agent.navigate(complete).pathStatus() == NativeStatus.SUCCESS,
                            "C/Java complete congestion query in both directions");
                    check(routeCost(agent) > 2 * baseline, "C/Java complete route keeps congestion costs");
                }
                traffic.observe(1, bounds, 4);
                try (var request = agent.navigateAsync(start, goal)) {
                    check(request.await(Duration.ofSeconds(10)), "async completion");
                    request.result();
                }
                check(routeCost(agent) > busy, "C/Java fresh async costs");
                traffic.advance(stamp, 2);
                agent.navigate(start, goal);
                check(routeCost(agent) == baseline, "C/Java expiry bypasses old cache");
                traffic.observe(1, bounds, 2);
            }
            agent.navigate(start, goal);
            check(routeCost(agent) > 2 * baseline, "Engine owns source after Java close");
            engine.congestion(null);
            agent.navigate(start, goal);
            check(routeCost(agent) == baseline, "C/Java detach");
        }
    }

    private static void formationLayout(RGN sdk) {
        var frame = NavigationTransform.at(new Vec3(3, 5, 7));
        for (var shape : FormationShape.values()) {
            if (shape == FormationShape.CUSTOM) continue;
            var layout = sdk.formationLayout(
                    5, .4F, frame, setup -> setup.shape(shape).corridorWidth(3));
            check(
                    layout.status() == PathResultStatus.SUCCESS
                            && layout.slots().size() == 5,
                    "native generated formation layout");
            check(
                    layout.slots().stream().allMatch(slot -> slot.position().z() == 7),
                    "layout retains world frame height");
            try {
                layout.slots().clear();
                throw new AssertionError("mutable formation targets");
            } catch (UnsupportedOperationException expected) {
                check(layout.slots().size() == 5, "immutable targets");
            }
        }
        var refused = sdk.formationLayout(5, .4F, frame, setup -> setup.maximumEvaluations(2));
        check(
                refused.status() == PathResultStatus.BUDGET_EXCEEDED
                        && refused.slots().isEmpty(),
                "layout quota does not expose partial targets");
    }

    static void run() {
        var sdk = RGN.loadDefault();
        JavaReservationContactsTest.run(sdk);
        formationLayout(sdk);
        trafficArbitration(sdk);
        reservedTraffic(sdk, false);
        reservedTraffic(sdk, true);
        try (var table = sdk.reservations(s -> s.maximumAgents(2).maximumPoints(4))) {
            var left = List.of(new TimedPoint(new Vec3(-2, 0, 0), 0), new TimedPoint(new Vec3(-2, 0, 0), 4));
            var right = List.of(new TimedPoint(new Vec3(2, 0, 0), 0), new TimedPoint(new Vec3(2, 0, 0), 4));
            table.advance(1, 0);
            var first = new ReservationRequest(1, .2F, left);
            var second = new ReservationRequest(2, .2F, right);
            check(
                    table.reserveAll(1, List.of(first, second)).status() == ReservationStatus.SUCCESS,
                    "atomic group publication");
            check(
                    table.reserveAll(1, List.of(first, new ReservationRequest(2, .2F, left)))
                                    .status()
                            == ReservationStatus.CONFLICT,
                    "group conflict refused");
            check(table.check(1, 1, .2F, right).otherAgent() == 2, "refused group preserves old peer");
            var sample = table.sample(1, 1, 2);
            check(
                    sample.status() == ReservationStatus.SUCCESS
                            && sample.position().x() == -2
                            && sample.velocity().x() == 0
                            && sample.radius() == .2F
                            && sample.nextSeconds() == 4,
                    "native schedule sample");
            check(
                    table.checkStep(1, 1, .2F, left.get(0), left.get(1)).status() == ReservationStatus.SUCCESS,
                    "native schedule tracking");
            check(
                    table.checkStep(1, 1, .2F, left.get(0), right.get(1)).status() == ReservationStatus.CONFLICT,
                    "native tracking deviation");
            check(
                    table.sample(2, 1, 2).status() == ReservationStatus.STALE
                            && table.sample(1, 1, 9).status() == ReservationStatus.INVALID_REQUEST,
                    "native sample invalidation");
            check(
                    table.reserveAll(
                                            1,
                                            List.of(
                                                    new ReservationRequest(1, .2F, right),
                                                    new ReservationRequest(2, .2F, left)))
                                    .status()
                            == ReservationStatus.SUCCESS,
                    "atomic owner replacement");
            check(
                    table.reserveAll(1, List.of(first, second, first)).status() == ReservationStatus.BUDGET_EXCEEDED,
                    "group capacity before payload allocation");
            var oversized = new ReservationRequest(1, .2F, Collections.nCopies(5, left.getFirst()));
            check(
                    table.reserveAll(1, List.of(oversized)).status() == ReservationStatus.BUDGET_EXCEEDED,
                    "group point quota");
            check(
                    table.reserveAll(2, List.of(oversized)).status() == ReservationStatus.STALE,
                    "group stale precedence");
        }
        var a = List.of(new TimedPoint(new Vec3(-1, 0, 0), 0), new TimedPoint(new Vec3(1, 0, 0), 2));
        var b = List.of(new TimedPoint(new Vec3(0, -1, 0), 0), new TimedPoint(new Vec3(0, 1, 0), 2));
        try (var table = sdk.reservations(
                s -> s.maximumAgents(2).maximumPoints(8).delayStepSeconds(.05).maximumDelaySteps(20))) {
            check(table.advance(7, 0) == ReservationStatus.SUCCESS, "reservation clock");
            check(table.reserve(7, 1, .1F, a).status() == ReservationStatus.SUCCESS, "reserve A");
            var hit = table.check(7, 2, .1F, b);
            check(
                    hit.status() == ReservationStatus.CONFLICT
                            && hit.otherAgent() == 1
                            && hit.seconds() > .8
                            && hit.seconds() < 1,
                    "continuous crossing, not vertex-only collision");
            check(table.reserve(7, 2, .1F, b).status() == ReservationStatus.CONFLICT, "atomic rejection");
            check(table.info().agents() == 1 && table.info().points() == 2, "rejected write unchanged");
            var scheduled = table.schedule(7, 2, .1F, b);
            check(
                    scheduled.conflict().status() == ReservationStatus.SUCCESS
                            && scheduled.delaySeconds() > 0
                            && scheduled.attempts() > 1
                            && scheduled.points().size() == 3,
                    "native departure scheduler");
            check(table.release(6, 1) == ReservationStatus.STALE, "stale release rejected");
            check(table.release(7, 1) == ReservationStatus.SUCCESS, "release owner");
            check(table.reserve(7, 2, .1F, b).status() == ReservationStatus.SUCCESS, "release makes space");
            check(
                    table.advance(8, 1) == ReservationStatus.SUCCESS
                            && table.info().agents() == 0,
                    "world invalidation");
            var oversized = Collections.nCopies(9, a.getFirst());
            check(table.check(7, 1, .1F, oversized).status() == ReservationStatus.STALE, "native status precedence");
            check(
                    table.check(8, 1, .1F, oversized).status() == ReservationStatus.BUDGET_EXCEEDED,
                    "bounded conversion");
        }
        var bounds = new Bounds3(new Vec3(-4, -4, -4), new Vec3(4, 4, 4));
        try (var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1));
                var traffic = sdk.congestion(s -> s.maximumObservations(2)
                        .halfLifeSeconds(2)
                        .expirySeconds(8)
                        .blendFactor(.5F)
                        .deadband(.1F)
                        .maximumPenalty(10)
                        .scope(CongestionScope.WORLD))) {
            var stamp = new AtomicReference<TrajectoryConstraintStamp>();
            var start = new Vec3(-2, -1, 0);
            var goal = new Vec3(2, 1, 0);
            float baseline;
            try (var route = volume.findPath(PathQuery.between(
                    start,
                    goal,
                    q -> q.callbacks(p -> p.traversalCost(c -> {
                        stamp.set(new TrajectoryConstraintStamp(c.domain(), c.source(), c.revision()));
                        return c.defaultValue();
                    }))))) {
                baseline = route.info().cost();
            }
            traffic.advance(stamp.get(), 0);
            traffic.observe(1, bounds, 2);
            check(traffic.observations().getFirst().pressure() == 2, "native observation codec");
            try (var snapshot = traffic.capture()) {
                traffic.advance(stamp.get(), 8);
                check(traffic.observations().isEmpty(), "observation expiry");
                try (var expired = traffic.capture();
                        var route = volume.findPath(PathQuery.between(start, goal, q -> q.customPolicy(expired)))) {
                    check(route.info().cost() == baseline, "expired cost restored");
                }
                try (var route = volume.findPath(PathQuery.between(start, goal, q -> q.customPolicy(snapshot)))) {
                    check(route.info().cost() > baseline, "immutable snapshot still influences native routing");
                }
                var previous = stamp.get();
                traffic.advance(
                        new TrajectoryConstraintStamp(previous.domain(), previous.source(), previous.revision() + 1),
                        9);
                try (var ignored = volume.findPath(PathQuery.between(start, goal, q -> q.customPolicy(snapshot)))) {
                    throw new AssertionError(
                            "world mutation accepted stale policy with " + ignored.pointCount() + " points");
                } catch (NativeException expected) {
                    check(expected.status() == NativeStatus.INVALID_ARGUMENT, "stale global policy status");
                }
            }
        }
        engineCongestion(sdk, bounds);
        engineReservations(sdk, bounds);
        physicalReservationReplay(sdk, bounds);
        coordinatedRecovery(sdk, bounds, false);
        coordinatedRecovery(sdk, bounds, true);
        coordinatedReplan(sdk, false);
        coordinatedReplan(sdk, true);
        coordinatedReplan(sdk, false, true);
        reorderedDeparture(sdk);
        try (var controller =
                sdk.createMovementController(AgentProfile.defaults(), MovementControllerConfig.defaults())) {
            var state = new MovementState(
                    new Vec3(0, 0, 0), new Vec3(2, 0, 0), Vec3.ZERO, new Vec3(1, 0, 0), new Vec3(0, 0, 1));
            controller.braking(true);
            check(controller.isBraking(), "FFM native braking state");
            for (int frame = 0; frame < 100; ++frame) {
                var command = controller.update(state, .03125F);
                check(command.valid() && !command.reachedPathEnd(), "FFM standalone braking command");
                state = integrate(state, command, .03125F);
            }
            check(state.velocity().equals(Vec3.ZERO), "FFM standalone braking reaches rest");
            controller.braking(false);
            check(!controller.isBraking(), "FFM native follow state");
        }
        var closed = sdk.reservations(s -> s.maximumPoints(2));
        closed.close();
        try {
            closed.info();
            throw new AssertionError("closed handle accepted");
        } catch (IllegalStateException expected) {
            /* checked ownership */
        }
    }

    private static void reservedTraffic(RGN sdk, boolean reverse) {
        float dt = .03125F;
        float sign = reverse ? -1 : 1;
        var bounds = new Bounds3(new Vec3(-12, -8, -3), new Vec3(12, 8, 3));
        try (var volume = sdk.createVolume(
                        VolumeConfig.configure(bounds, s -> s.voxelSize(.5F).obstaclePadding(0)));
                var engine = sdk.createNavigationEngine(NavigationEngineConfig.defaults());
                var traffic = sdk.congestion(s -> s.scope(CongestionScope.WORLD)
                        .blendFactor(1)
                        .deadband(0)
                        .maximumPenalty(100));
                var table = sdk.reservations(s -> s.maximumPoints(10000));
                var first =
                        engine.agent(s -> s.flight().radius(.25F).height(.5F).speed(3));
                var second =
                        engine.agent(s -> s.flight().radius(.25F).height(.5F).speed(3))) {
            engine.addVolume(volume);
            table.advance(1, 0);
            traffic.advance(new TrajectoryConstraintStamp(NavigationDomains.VOLUME, 91, 1), 0);
            engine.congestion(traffic);
            var agents = List.of(first, second);
            var states = new MovementState[] {
                MovementState.stationaryAt(new Vec3(-8 * sign, -2, 0)),
                MovementState.stationaryAt(new Vec3(-8 * sign, 2, 0))
            };
            for (int i = 0; i < 2; ++i) {
                agents.get(i)
                        .reservations(ReservationExecution.of(table, 1, i + 1).body(.5F, Vec3.ZERO));
                agents.get(i)
                        .navigate(
                                states[i].position(),
                                new Vec3(8 * sign, states[i].position().y(), 0));
            }
            try (var controller =
                    sdk.createMovementController(AgentProfile.defaults(), MovementControllerConfig.defaults())) {
                try {
                    controller.snapshot().close();
                    throw new AssertionError("empty controller snapshot accepted");
                } catch (NativeException expected) {
                    check(expected.status() == NativeStatus.NOT_READY, "unsupported snapshot is explicit");
                }
                try (var plan = first.motionPlan()) {
                    controller.setMotionPlan(plan);
                }
                var state = states[0];
                for (int i = 0; i < 8; ++i) state = integrate(state, controller.update(state, dt), dt);
                try (var copy = controller.snapshot()) {
                    check(copy.progress().equals(controller.progress()), "snapshot preserves native progress");
                    check(
                            copy.update(state, dt).equals(controller.update(state, dt)),
                            "snapshot preserves the next command");
                    controller.clear();
                    check(copy.update(state, dt).valid(), "snapshot retains its plan independently");
                }
            }
            var observations = List.of(
                    new NavigationReservationObservation(first, states[0]),
                    new NavigationReservationObservation(second, states[1]));
            check(
                    engine.recoverReservations(
                                            table,
                                            observations,
                                            s -> s.step(dt)
                                                    .steps(2048)
                                                    .points(10000)
                                                    .delay(true))
                                    .status()
                            == PathResultStatus.SUCCESS,
                    "FFM initial reserved group");
            traffic.observe(1, new Bounds3(new Vec3(-3, -3, -3), new Vec3(3, 3, 3)), 30);
            var settings = TrafficConfig.configure(s -> s.enabled(true)
                    .intervalSeconds(.5)
                    .cooldownSeconds(2)
                    .minimumGainSeconds(.1)
                    .minimumGainRatio(.01)
                    .forecastTimeStep(dt)
                    .maximumForecastSteps(2048));
            var recovery = ReservationRecoveryConfig.configure(
                    s -> s.step(dt).steps(2048).points(10000).delay(true));
            var result = engine.reconsiderReservations(table, observations, settings, recovery);
            check(
                    result.traffic().decision() == TrafficDecision.REPLACED
                            && result.traffic().candidateSeconds()
                                    < result.traffic().currentSeconds()
                            && result.current().schedules().size() == 2
                            && result.candidate().schedules().size() == 2,
                    "FFM collective traffic publishes an improved complete group");
            check(
                    engine.reconsiderReservations(table, observations, settings, recovery)
                                    .traffic()
                                    .decision()
                            == TrafficDecision.DEFERRED,
                    "FFM group cooldown");
            int frame = 0;
            for (; frame < 2048; ++frame) {
                table.advance(1, frame * (double) dt);
                boolean complete = true;
                for (int i = 0; i < 2; ++i) {
                    if (agents.get(i).status().state() == NavigationEngineAgentState.SUCCEEDED) continue;
                    complete = false;
                    var command = agents.get(i).update(states[i], dt).movement();
                    check(command.valid(), "FFM reserved traffic remains physically executable");
                    states[i] = integrate(states[i], command, dt);
                }
                if (complete) break;
            }
            check(frame < 2048, "FFM both agents arrive after collective traffic arbitration");
        }
    }

    private static void trafficArbitration(RGN sdk) {
        var bounds = new Bounds3(new Vec3(-12, -8, -3), new Vec3(12, 8, 3));
        try (var volume = sdk.createVolume(VolumeConfig.defaults(bounds, .5F));
                var engine = sdk.createNavigationEngine(NavigationEngineConfig.defaults());
                var traffic = sdk.congestion(
                        s -> s.scope(CongestionScope.WORLD).blendFactor(1).maximumPenalty(100));
                var agent = engine.agent(s -> s.flight()
                        .radius(.2F)
                        .height(.4F)
                        .speed(4)
                        .traffic(t -> t.enabled(true)
                                .intervalSeconds(.03125)
                                .cooldownSeconds(2)
                                .minimumGainSeconds(.1)
                                .minimumGainRatio(.01)
                                .forecastTimeStep(.03125F)
                                .maximumForecastSteps(2048)))) {
            engine.addVolume(volume);
            traffic.advance(new TrajectoryConstraintStamp(NavigationDomains.VOLUME, 91, 1), 0);
            engine.congestion(traffic);
            var start = new Vec3(-8, 0, 0);
            agent.navigate(start, new Vec3(8, 0, 0));
            check(agent.trafficStatus().decision() == TrafficDecision.DEFERRED, "no fabricated comparison");
            traffic.observe(1, new Bounds3(new Vec3(-3, -1, -3), new Vec3(3, 1, 3)), 30);
            var frame = agent.update(MovementState.stationaryAt(start), .03125F);
            var result = agent.trafficStatus();
            check(
                    result.decision() == TrafficDecision.REPLACED
                            && result.status() == PathResultStatus.SUCCESS
                            && result.candidateSeconds() < result.currentSeconds()
                            && result.forecastSteps() > 0,
                    "native scored traffic replacement through Java");
            check(frame.state() == NavigationEngineAgentState.MOVING, "replacement keeps movement active");
            agent.traffic(t -> t.enabled(true).intervalSeconds(.03125).maximumForecastSteps(1));
            frame = agent.update(MovementState.stationaryAt(start), .03125F);
            check(
                    agent.trafficStatus().status() == PathResultStatus.BUDGET_EXCEEDED
                            && frame.state() == NavigationEngineAgentState.MOVING,
                    "failed candidate preserves Java agent route");
        }
    }

    private static MovementState integrate(MovementState state, MovementCommand command, float dt) {
        var p = state.position();
        var v = command.desiredVelocity();
        return new MovementState(
                new Vec3(p.x() + v.x() * dt, p.y() + v.y() * dt, p.z() + v.z() * dt),
                v,
                command.desiredAcceleration(),
                command.desiredForward(),
                command.desiredUp());
    }

    private static void reorderedDeparture(RGN sdk) {
        float dt = .03125F;
        var bounds = new Bounds3(new Vec3(-10, -10, -4), new Vec3(10, 10, 4));
        try (var engine = sdk.createNavigationEngine(NavigationEngineConfig.defaults());
                var volume = sdk.createVolume(
                        VolumeConfig.configure(bounds, s -> s.voxelSize(.5F).obstaclePadding(0)));
                var table = sdk.reservations(s -> s.maximumPoints(8192));
                var first =
                        engine.agent(s -> s.flight().radius(.25F).height(.5F).speed(2));
                var second =
                        engine.agent(s -> s.flight().radius(.25F).height(.5F).speed(2))) {
            engine.addVolume(volume);
            table.advance(1, 0);
            var agents = List.of(first, second);
            var states = new MovementState[] {
                MovementState.stationaryAt(new Vec3(-6, 0, 0)), MovementState.stationaryAt(Vec3.ZERO)
            };
            var goals = List.of(new Vec3(6, 0, 0), new Vec3(0, 6, 0));
            for (int i = 0; i < agents.size(); ++i) {
                agents.get(i)
                        .reservations(ReservationExecution.of(table, 1, i + 1).body(.5F, Vec3.ZERO));
                agents.get(i).navigate(states[i].position(), goals.get(i));
            }
            var observations = List.of(
                    new NavigationReservationObservation(first, states[0]),
                    new NavigationReservationObservation(second, states[1]));
            check(
                    engine.recoverReservations(
                                            table,
                                            observations,
                                            s -> s.step(dt)
                                                    .steps(1024)
                                                    .points(4096)
                                                    .delay(true))
                                    .status()
                            != PathResultStatus.SUCCESS,
                    "FFM input priority refused");
            check(
                    engine.recoverReservations(
                                            table,
                                            observations,
                                            s -> s.step(dt)
                                                    .steps(1024)
                                                    .points(4096)
                                                    .delay(true)
                                                    .orders(2))
                                    .status()
                            == PathResultStatus.SUCCESS,
                    "FFM fluent order budget admits blocked group");
            int frame = 0;
            for (; frame < 1024; ++frame) {
                table.advance(1, frame * (double) dt);
                boolean complete = true;
                for (int i = 0; i < agents.size(); ++i) {
                    if (agents.get(i).status().state() == NavigationEngineAgentState.SUCCEEDED) continue;
                    complete = false;
                    var command = agents.get(i).update(states[i], dt).movement();
                    check(command.valid(), "FFM reordered physical movement");
                    states[i] = integrate(states[i], command, dt);
                }
                if (complete) break;
            }
            check(frame < 1024, "FFM reordered group arrives");
        }
    }

    private static void coordinatedReplan(RGN sdk, boolean formation) {
        coordinatedReplan(sdk, formation, false);
    }

    private static void coordinatedReplan(RGN sdk, boolean formation, boolean catalog) {
        float dt = .03125F;
        var bounds = new Bounds3(new Vec3(-16, -16, -16), new Vec3(16, 16, 16));
        var config = ReservationRecoveryConfig.configure(
                s -> s.step(dt).steps(2048).points(8192).delay(true));
        try (var engine = sdk.createNavigationEngine(
                        NavigationEngineConfig.defaults().withWorkers(4));
                var volume = sdk.createVolume(
                        VolumeConfig.configure(bounds, s -> s.voxelSize(.5F).obstaclePadding(0)));
                var table = sdk.reservations(s -> s.maximumPoints(8192));
                var first =
                        engine.agent(s -> s.flight().radius(.25F).height(.5F).speed(3));
                var second =
                        engine.agent(s -> s.flight().radius(.25F).height(.5F).speed(3))) {
            engine.addVolume(volume);
            table.advance(1, 0);
            var agents = List.of(first, second);
            var states = new MovementState[] {
                MovementState.stationaryAt(new Vec3(-8, -4, 0)), MovementState.stationaryAt(new Vec3(-8, 4, 0))
            };
            for (int i = 0; i < 2; ++i) {
                agents.get(i)
                        .reservations(ReservationExecution.of(table, 1, i + 1).body(.4F, Vec3.ZERO));
            }
            var observations = List.of(
                    new NavigationReservationObservation(first, states[0]),
                    new NavigationReservationObservation(second, states[1]));
            var goals = List.of(new Vec3(8, -4, 0), new Vec3(8, 4, 0));
            check(
                    engine.navigateReservations(
                                                    table,
                                                    observations,
                                                    goals,
                                                    s -> s.step(dt).steps(2048).points(2))
                                            .status()
                                    == PathResultStatus.BUDGET_EXCEEDED
                            && first.status().state() == NavigationEngineAgentState.IDLE
                            && second.status().state() == NavigationEngineAgentState.IDLE,
                    "FFM refused group start preserves idle agents");
            try {
                engine.navigateReservations(table, observations, goals.subList(0, 1), config);
                throw new AssertionError("mismatched group goals accepted");
            } catch (IllegalArgumentException expected) {
                check(first.status().state() == NavigationEngineAgentState.IDLE, "invalid input did not publish");
            }
            var unsupported = engine.navigateReservationCatalog(
                    table,
                    observations,
                    goals,
                    s -> s.strategy(ReservationRouteAlgorithm.ARRIVAL_SUBREGIONS),
                    s -> s.step(dt).steps(2048).points(8192));
            check(
                    unsupported.recovery().status() == PathResultStatus.INVALID_REQUEST
                            && first.status().state() == NavigationEngineAgentState.IDLE,
                    "FFM Ground subset mode explicitly refuses Volume before publication");
            var routes = ReservationRouteCatalogConfig.configure(s -> s.routes(2));
            if (catalog) {
                var refused = engine.navigateReservationCatalog(
                        table,
                        observations,
                        goals,
                        s -> s.routes(2).bytes(1),
                        s -> s.step(dt).steps(2048).points(8192));
                check(
                        refused.recovery().status() == PathResultStatus.BUDGET_EXCEEDED
                                && first.status().state() == NavigationEngineAgentState.IDLE
                                && second.status().state() == NavigationEngineAgentState.IDLE,
                        "FFM catalog preparation quota preserves idle agents");
            }
            var slots = List.of(
                    FormationSlot.configure(s -> s.id(11).position(goals.get(0)).clearance(1)),
                    FormationSlot.configure(s -> s.id(22).position(goals.get(1)).clearance(1)));
            if (formation) {
                var refused = engine.navigateFormation(
                        table,
                        observations,
                        NavigationTransform.at(Vec3.ZERO),
                        s -> s.shape(FormationShape.CUSTOM).maximumEvaluations(1),
                        slots,
                        s -> s.step(dt).steps(2048).points(8192).delay(true));
                check(
                        refused.admission().status() == PathResultStatus.BUDGET_EXCEEDED
                                && first.status().state() == NavigationEngineAgentState.IDLE
                                && second.status().state() == NavigationEngineAgentState.IDLE,
                        "FFM formation quota is atomic");
                var admitted = engine.navigateFormation(
                        table,
                        observations,
                        NavigationTransform.at(Vec3.ZERO),
                        s -> s.shape(FormationShape.CUSTOM),
                        slots,
                        s -> s.step(dt).steps(2048).points(8192).delay(true));
                check(
                        admitted.placement().info().status() == PathResultStatus.SUCCESS
                                && admitted.admission().status() == PathResultStatus.SUCCESS
                                && admitted.placement().assignments().getFirst().agent() == 1
                                && admitted.placement().assignments().getFirst().slot() == 11,
                        "FFM fine formation targets and schedules");
            } else if (catalog) {
                var admitted = engine.navigateReservationCatalog(table, observations, goals, routes, config);
                check(
                        admitted.recovery().status() == PathResultStatus.SUCCESS
                                && admitted.selectedRoutes().size() == 2
                                && admitted.fineQueries() == 4
                                && admitted.preparedRoutes() >= 2
                                && admitted.metrics().highLevelAdmissions() > 0,
                        "FFM native fine catalog selection and work metrics");
            } else {
                check(
                        engine.navigateReservations(table, observations, goals, config)
                                        .status()
                                == PathResultStatus.SUCCESS,
                        "FFM idle group destinations and schedules admitted together");
            }
            var original = table.sample(1, 1, 2);
            for (int x = 30; x <= 34; ++x)
                for (int y = 18; y <= 46; ++y) for (int z = 28; z <= 36; ++z) volume.setOccupied(x, y, z, true);
            engine.notifyChanged(new Bounds3(new Vec3(-1, -7, -2), new Vec3(1, 7, 2)));
            for (int i = 0; i < 3; ++i)
                check(
                        first.update(states[0], dt).state() == NavigationEngineAgentState.AWAITING_PATH,
                        "FFM reserved agent waits for group replan");
            check(
                    engine.recoverReservations(table, observations, config).status() == PathResultStatus.STALE_VOLUME,
                    "FFM stale paths cannot be rescheduled");
            check(
                    engine.replanReservations(
                                                    table,
                                                    observations,
                                                    s -> s.step(dt).points(2))
                                            .status()
                                    == PathResultStatus.BUDGET_EXCEEDED
                            && table.sample(1, 1, 2).equals(original),
                    "FFM atomic replan refuses insufficient output budget");
            if (formation) {
                var rebuilt = engine.navigateFormation(
                        table,
                        observations,
                        NavigationTransform.at(Vec3.ZERO),
                        FormationConfig.configure(s -> s.shape(FormationShape.CUSTOM)),
                        slots,
                        config);
                check(
                        rebuilt.placement().info().status() == PathResultStatus.SUCCESS
                                && rebuilt.admission().status() == PathResultStatus.SUCCESS,
                        "FFM formation recomputed on edited terrain");
            } else if (catalog) {
                var rebuilt = engine.replanReservationCatalog(table, observations, routes, config);
                check(
                        rebuilt.recovery().status() == PathResultStatus.SUCCESS
                                && rebuilt.selectedRoutes().size() == 2
                                && rebuilt.fineQueries() == 4,
                        "FFM native catalog recomputed on edited terrain");
            } else {
                check(
                        engine.replanReservations(table, observations, config).status() == PathResultStatus.SUCCESS,
                        "FFM edited volume routes and schedules admitted together");
            }
            int frame = 0;
            for (; frame < 2048; ++frame) {
                table.advance(1, frame * (double) dt);
                boolean complete = true;
                for (int i = 0; i < 2; ++i) {
                    if (agents.get(i).status().state() == NavigationEngineAgentState.SUCCEEDED) continue;
                    complete = false;
                    var command = agents.get(i).update(states[i], dt).movement();
                    check(command.valid(), "FFM replanned movement remains executable");
                    states[i] = integrate(states[i], command, dt);
                    var p = states[i].position();
                    check(
                            Math.abs(p.x()) > 1.25F || Math.abs(p.y()) > 7.25F || Math.abs(p.z()) > 2.25F,
                            "FFM physical agent avoids edited wall: " + p);
                }
                if (complete) break;
            }
            check(frame < 2048, "FFM both agents arrive after edited terrain");
        }
    }

    private static void coordinatedRecovery(RGN sdk, Bounds3 bounds, boolean delayed) {
        float dt = .03125F;
        var config = ReservationRecoveryConfig.configure(
                s -> s.step(dt).steps(1024).agents(2).points(4096));
        try (var engine = sdk.createNavigationEngine(NavigationEngineConfig.defaults());
                var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1));
                var table = sdk.reservations(s -> s.maximumAgents(3).maximumPoints(4096));
                var first = engine.agent(s -> s.flight());
                var second = engine.agent(s -> s.flight())) {
            engine.addVolume(volume);
            table.advance(1, 0);
            var agents = List.of(first, second);
            var states = new MovementState[] {
                MovementState.stationaryAt(new Vec3(-2, -2, 0)), MovementState.stationaryAt(new Vec3(-2, 2, 0))
            };
            for (int i = 0; i < 2; ++i) {
                agents.get(i)
                        .navigate(
                                states[i].position(),
                                new Vec3(2, states[i].position().y(), 0));
                agents.get(i)
                        .reservations(ReservationExecution.of(table, 1, i + 1).body(1, Vec3.ZERO));
            }
            var observations = List.of(
                    new NavigationReservationObservation(first, states[0]),
                    new NavigationReservationObservation(second, states[1]));
            var recovered = engine.recoverReservations(table, observations, config);
            check(
                    recovered.status() == PathResultStatus.SUCCESS
                            && recovered.schedules().size() == 2,
                    "FFM atomic initial recovery group");
            for (int frame = 0; frame < 12; ++frame) {
                table.advance(1, frame * (double) dt);
                for (int i = 0; i < 2; ++i) {
                    var command = agents.get(i).update(states[i], dt).movement();
                    check(command.valid(), "FFM group scheduled movement");
                    states[i] = integrate(states[i], command, dt);
                }
            }
            table.advance(1, 12 * (double) dt);
            for (int i = 0; i < 2; ++i) {
                var before = states[i];
                states[i] = new MovementState(
                        new Vec3(before.position().x(), before.position().y() + .2F, 0),
                        before.velocity(),
                        before.acceleration(),
                        before.forward(),
                        before.up());
                check(!agents.get(i).update(states[i], dt).movement().valid(), "FFM pose drift refused");
            }
            observations = List.of(
                    new NavigationReservationObservation(first, states[0]),
                    new NavigationReservationObservation(second, states[1]));
            var old = table.sample(1, 1, 12 * (double) dt);
            var refused = engine.recoverReservations(
                    table, observations, s -> s.step(dt).points(2));
            check(
                    refused.status() == PathResultStatus.BUDGET_EXCEEDED
                            && old.equals(table.sample(1, 1, 12 * (double) dt)),
                    "FFM atomic quota refusal");
            long frameOffset = 12;
            for (boolean braking : new boolean[] {true, false}) {
                if (delayed && !braking) {
                    for (int i = 0; i < 2; ++i)
                        agents.get(i).navigate(states[i].position(), new Vec3(2, i == 0 ? 2 : -2, 0));
                }
                observations = List.of(
                        new NavigationReservationObservation(first, states[0]),
                        new NavigationReservationObservation(second, states[1]));
                table.advance(1, frameOffset * (double) dt);
                recovered = engine.recoverReservations(
                        table,
                        observations,
                        c -> c.step(dt)
                                .steps(1024)
                                .agents(2)
                                .points(4096)
                                .brake(braking)
                                .delay(delayed));
                check(
                        recovered.status() == PathResultStatus.SUCCESS && recovered.failedAgent() == -1,
                        "FFM recovery resumes retained controllers");
                check(
                        recovered
                                .schedules()
                                .getFirst()
                                .points()
                                .getFirst()
                                .position()
                                .equals(states[0].position()),
                        "FFM recovered schedule starts at observation");
                if (delayed && !braking)
                    check(
                            recovered
                                    .schedules()
                                    .get(1)
                                    .points()
                                    .get(0)
                                    .position()
                                    .equals(recovered
                                            .schedules()
                                            .get(1)
                                            .points()
                                            .get(1)
                                            .position()),
                            "FFM crossing departure wait");
                final double startSeconds = frameOffset * (double) dt;
                var arrivalFrames = recovered.schedules().stream()
                        .mapToLong(schedule -> Math.round((schedule.points()
                                                .get(schedule.points().size() - 2)
                                                .seconds()
                                        - startSeconds)
                                / dt))
                        .toArray();
                long frames = Math.max(arrivalFrames[0], arrivalFrames[1]);
                for (long frame = 0; frame < frames; ++frame) {
                    table.advance(1, (frameOffset + frame) * (double) dt);
                    for (int i = 0; i < 2; ++i) {
                        if (frame >= arrivalFrames[i]) continue;
                        var command = agents.get(i).update(states[i], dt).movement();
                        check(command.valid(), "FFM recovered command");
                        states[i] = integrate(states[i], command, dt);
                    }
                }
                for (int i = 0; i < 2; ++i)
                    check(
                            states[i].equals(recovered.schedules().get(i).terminal()),
                            "FFM exact recovered terminal state");
                frameOffset += frames;
                check(
                        first.status().state()
                                == (braking ? NavigationEngineAgentState.MOVING : NavigationEngineAgentState.SUCCEEDED),
                        "FFM braking is distinct from arrival and permits resumption");
            }
        }
    }

    private static void physicalReservationReplay(RGN sdk, Bounds3 bounds) {
        var start = new Vec3(-2, 0, 0);
        var goal = new Vec3(2, 0, 0);
        float dt = .03125F;
        try (var engine = sdk.createNavigationEngine(NavigationEngineConfig.defaults());
                var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1));
                var table = sdk.reservations(s -> s.maximumAgents(2).maximumPoints(4096))) {
            engine.addVolume(volume);
            table.advance(1, 0);
            try (var agent = engine.agent(s -> s.flight())) {
                agent.navigate(start, goal);
                var state = MovementState.stationaryAt(start);
                var schedule =
                        agent.reservationTrajectory(state, s -> s.step(dt).steps(1024));
                check(schedule.status() == PathResultStatus.SUCCESS, "Java physical preview");
                check(
                        table.reserve(1, 1, 1.01F, schedule.points()).status() == ReservationStatus.SUCCESS,
                        "publish actual controller schedule through FFM");
                agent.reservations(ReservationExecution.of(table, 1, 1).body(1, Vec3.ZERO));
                for (long step = 0; step < schedule.steps(); ++step) {
                    table.advance(1, step * (double) dt);
                    var frame = agent.update(state, dt);
                    var command = frame.movement();
                    check(command.valid(), "reserved FFM movement stays executable");
                    state = integrate(state, command, dt);
                    check(
                            frame.state()
                                    == (step + 1 == schedule.steps()
                                            ? NavigationEngineAgentState.SUCCEEDED
                                            : NavigationEngineAgentState.MOVING),
                            "reserved FFM arrival matches preview duration");
                }
                check(
                        state.position().equals(schedule.terminal().position())
                                && state.velocity().equals(Vec3.ZERO)
                                && state.acceleration().equals(Vec3.ZERO),
                        "Java replay reaches native terminal state at rest");
            }
        }
    }

    private static void engineReservations(RGN sdk, Bounds3 bounds) {
        var start = new Vec3(-2, 0, 0);
        var goal = new Vec3(2, 0, 0);
        var offset = new Vec3(0, 0, .5F);
        var center = new Vec3(start.x(), start.y(), start.z() + offset.z());
        var hold = List.of(new TimedPoint(center, 0), new TimedPoint(center, 10));
        try (var engine = sdk.createNavigationEngine(NavigationEngineConfig.defaults());
                var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1));
                var table = sdk.reservations(s -> s.maximumAgents(2).maximumPoints(8))) {
            engine.addVolume(volume);
            table.advance(1, 0);
            check(table.reserve(1, 71, 1.25F, hold).status() == ReservationStatus.SUCCESS, "gate occupancy");
            var config = ReservationExecution.of(table, 1, 71).body(1, offset);
            try (var agent = engine.agent(s -> s.flight().reservations(config))) {
                agent.navigate(start, goal);
                var preview = agent.reservationTrajectory(
                        MovementState.stationaryAt(start),
                        s -> s.step(.03125F).steps(1024).hold(2).offset(offset));
                check(
                        preview.status() == PathResultStatus.SUCCESS
                                && preview.points().size() > 20
                                && preview.terminal().velocity().equals(Vec3.ZERO)
                                && preview.terminal().acceleration().equals(Vec3.ZERO),
                        "fluent native physical schedule reaches rest");
                var limited = agent.reservationTrajectory(MovementState.stationaryAt(start), s -> s.steps(1));
                check(
                        limited.status() == PathResultStatus.BUDGET_EXCEEDED
                                && limited.points().isEmpty(),
                        "native schedule quota does not publish a prefix");
                try {
                    agent.reservationExecutionStatus();
                    throw new AssertionError("unchecked reservation reported as accepted");
                } catch (NativeException expected) {
                    check(expected.status() == NativeStatus.INVALID_ARGUMENT, "no result before native check");
                }
                check(
                        agent.update(MovementState.stationaryAt(start), .03125F)
                                .movement()
                                .valid(),
                        "ABI Engine execution gate accepts a step within tracking margin");
                check(agent.reservationExecutionStatus().status() == ReservationStatus.SUCCESS, "ABI gate result");
                table.reserve(1, 71, 1, hold);
                agent.navigate(start, goal);
                var waiting = agent.update(MovementState.stationaryAt(start), .03125F);
                check(
                        waiting.state() == NavigationEngineAgentState.MOVING
                                && waiting.movement().valid()
                                && waiting.movement().desiredVelocity().equals(new Vec3(0, 0, 0)),
                        "ABI gate executes the reserved stationary wait");
                check(agent.reservationExecutionStatus().status() == ReservationStatus.SUCCESS, "ABI wait status");
                check(table.info().agents() == 1, "wait retains occupied reservation");
                table.advance(2, 0);
                agent.navigate(start, goal);
                check(
                        !agent.update(MovementState.stationaryAt(start), .03125F)
                                        .movement()
                                        .valid()
                                && agent.reservationExecutionStatus().status() == ReservationStatus.STALE,
                        "ABI gate rejects world changes");
                agent.withoutReservations();
                agent.navigate(start, goal);
                check(
                        agent.update(MovementState.stationaryAt(start), .03125F)
                                .movement()
                                .valid(),
                        "explicit detach restores ordinary locomotion");
                try (var owned = sdk.reservations(s -> s.maximumPoints(2))) {
                    owned.advance(1, 0);
                    owned.reserve(1, 71, 1, hold);
                    agent.reservations(ReservationExecution.of(owned, 1, 71).body(1, offset));
                }
                agent.navigate(start, goal);
                check(
                        agent.update(MovementState.stationaryAt(start), .03125F)
                                        .movement()
                                        .valid()
                                && agent.reservationExecutionStatus().status() == ReservationStatus.SUCCESS,
                        "Engine retains the source after closing the Java table handle");
            }
            try (var ignored = engine.agent(s -> s.noLocomotion().reservations(config))) {
                throw new AssertionError("observation-only binding accepted " + ignored);
            } catch (NativeException expected) {
                check(expected.status() == NativeStatus.INVALID_ARGUMENT, "unsupported mode refused atomically");
            }
        }
    }
}

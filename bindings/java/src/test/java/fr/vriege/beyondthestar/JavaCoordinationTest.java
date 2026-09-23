package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.coordination.CongestionObservation;
import fr.vriege.beyondthestar.navigation.coordination.CongestionScope;
import fr.vriege.beyondthestar.navigation.coordination.ReservationExecution;
import fr.vriege.beyondthestar.navigation.coordination.ReservationRequest;
import fr.vriege.beyondthestar.navigation.coordination.ReservationStatus;
import fr.vriege.beyondthestar.navigation.coordination.TimedPoint;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineAgent;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineAgentState;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineConfig;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConstraintStamp;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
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

    private static void engineCongestion(BeyondTheStars sdk, Bounds3 bounds) {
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

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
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
        var closed = sdk.reservations(s -> s.maximumPoints(2));
        closed.close();
        try {
            closed.info();
            throw new AssertionError("closed handle accepted");
        } catch (IllegalStateException expected) {
            /* checked ownership */
        }
    }

    private static void engineReservations(BeyondTheStars sdk, Bounds3 bounds) {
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
                var refused = agent.update(MovementState.stationaryAt(start), .03125F);
                check(
                        refused.state() == NavigationEngineAgentState.FAILED
                                && !refused.movement().valid(),
                        "ABI gate refuses an early departure without overriding dynamics");
                check(agent.reservationExecutionStatus().status() == ReservationStatus.CONFLICT, "ABI typed conflict");
                check(table.info().agents() == 1, "gate refusal retains occupied reservation");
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
                        !agent.update(MovementState.stationaryAt(start), .03125F)
                                        .movement()
                                        .valid()
                                && agent.reservationExecutionStatus().status() == ReservationStatus.CONFLICT,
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

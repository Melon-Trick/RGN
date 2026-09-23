package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.coordination.CongestionScope;
import fr.vriege.beyondthestar.navigation.coordination.ReservationStatus;
import fr.vriege.beyondthestar.navigation.coordination.TimedPoint;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineAgent;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineConfig;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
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
        var closed = sdk.reservations(s -> s.maximumPoints(2));
        closed.close();
        try {
            closed.info();
            throw new AssertionError("closed handle accepted");
        } catch (IllegalStateException expected) {
            /* checked ownership */
        }
    }
}

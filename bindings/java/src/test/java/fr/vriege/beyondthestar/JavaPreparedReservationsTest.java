package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.coordination.CongestionScope;
import fr.vriege.beyondthestar.navigation.coordination.MotionSchedule;
import fr.vriege.beyondthestar.navigation.coordination.PreparedReservation;
import fr.vriege.beyondthestar.navigation.coordination.PreparedReservationCatalog;
import fr.vriege.beyondthestar.navigation.coordination.PreparedTrafficAgent;
import fr.vriege.beyondthestar.navigation.coordination.ReservationCbsConfig;
import fr.vriege.beyondthestar.navigation.coordination.ReservationExecution;
import fr.vriege.beyondthestar.navigation.coordination.ReservationRecoveryConfig;
import fr.vriege.beyondthestar.navigation.coordination.ReservationStatus;
import fr.vriege.beyondthestar.navigation.coordination.TimedPoint;
import fr.vriege.beyondthestar.navigation.engine.TrafficDecision;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConstraintStamp;
import fr.vriege.beyondthestar.runtime.ExecutionControl;
import java.util.List;

final class JavaPreparedReservationsTest {
    private JavaPreparedReservationsTest() {}

    private static MovementState state(Vec3 position) {
        return new MovementState(position, Vec3.ZERO, Vec3.ZERO, Vec3.FORWARD, Vec3.UP);
    }

    private static MotionSchedule forecast(Vec3 start, Vec3 goal) {
        return new MotionSchedule(
                PathResultStatus.SUCCESS,
                List.of(new TimedPoint(start, 0), new TimedPoint(goal, 4), new TimedPoint(goal, 5)),
                state(goal),
                16);
    }

    private static ReservationRecoveryConfig controlled(ReservationRecoveryConfig source, ExecutionControl execution) {
        var cbs = source.cbsSettings();
        return new ReservationRecoveryConfig(
                source.timeStep(),
                source.trackingMargin(),
                source.maximumSteps(),
                source.goalHoldSeconds(),
                source.maximumAgents(),
                source.maximumPoints(),
                source.braking(),
                source.delayDeparture(),
                source.maximumPriorityOrders(),
                source.algorithm(),
                new ReservationCbsConfig(
                        cbs.maximumNodes(),
                        cbs.maximumExpansions(),
                        cbs.maximumBytes(),
                        cbs.memoryBudget(),
                        execution));
    }

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        try (var table = sdk.reservations(
                        c -> c.maximumPoints(128).maximumDelaySteps(32).delayStepSeconds(.25));
                var foreign = sdk.reservations(c -> c.maximumPoints(128))) {
            require(table.advance(1, 0) == ReservationStatus.SUCCESS, "clock");
            var fromA = new Vec3(-2, 0, 0);
            var toA = new Vec3(2, 0, 0);
            var fromB = new Vec3(0, -2, 0);
            var toB = new Vec3(0, 2, 0);
            var a = PreparedReservation.of(
                    ReservationExecution.of(table, 1, 1).body(.4F, Vec3.ZERO), state(fromA), forecast(fromA, toA));
            var b = PreparedReservation.of(
                    ReservationExecution.of(table, 1, 2).body(.4F, Vec3.ZERO), state(fromB), forecast(fromB, toB));
            var config = ReservationRecoveryConfig.configure(c -> c.step(.25F)
                    .margin(0)
                    .steps(64)
                    .points(128)
                    .agents(2)
                    .hold(1)
                    .delay(true)
                    .orders(2));
            var rejected = table.publishPrepared(List.of(a, b), config);
            require(
                    rejected.status() == PathResultStatus.NO_PATH
                            && table.info().agents() == 0,
                    "non-pausable crossing refuses atomically");
            try (var congestion = sdk.congestion(c -> c.scope(CongestionScope.WORLD))) {
                var stamp = new TrajectoryConstraintStamp(NavigationDomains.VOLUME, 91, 1);
                congestion.advance(stamp, 0);
                try (var policy = congestion.capture()) {
                    var fast = PreparedReservation.of(
                            a.execution(),
                            a.observed(),
                            new MotionSchedule(
                                    PathResultStatus.SUCCESS,
                                    List.of(new TimedPoint(fromA, 0), new TimedPoint(toA, 2), new TimedPoint(toA, 3)),
                                    state(toA),
                                    8));
                    var stamps = List.of(stamp, stamp);
                    var compared = table.comparePrepared(
                            List.of(new PreparedTrafficAgent(a, fast, stamps, stamps, 2, toA, toA)),
                            policy,
                            c -> c.forecastTimeStep(.25F),
                            c -> c.step(.25F).hold(1).points(128));
                    require(
                            compared.traffic().decision() == TrafficDecision.REPLACED
                                    && compared.traffic().currentSeconds() == 4
                                    && compared.traffic().candidateSeconds() == 2
                                    && table.info().agents() == 0,
                            "prepared alternatives compared without publication");
                    var equal = table.comparePrepared(
                            List.of(new PreparedTrafficAgent(a, a, stamps, stamps, 2, toA, toA)),
                            policy,
                            c -> c.forecastTimeStep(.25F),
                            c -> c.step(.25F).hold(1).points(128));
                    require(equal.traffic().decision() == TrafficDecision.RETAINED, "equal prepared routes retained");
                }
            }
            var result = table.publishPrepared(List.of(a.waiting(true), b.waiting(true)), config);
            require(
                    result.status() == PathResultStatus.SUCCESS
                            && result.schedules().size() == 2,
                    "native priorities admit crossing");
            require(
                    result.schedules().stream().anyMatch(s -> s.points().size() > 3),
                    "conflicting crossing needs a real start wait");
            var cbs = ReservationRecoveryConfig.configure(c -> c.step(.25F)
                    .margin(0)
                    .steps(64)
                    .points(128)
                    .agents(2)
                    .hold(1)
                    .delay(true)
                    .cbs(s -> s.nodes(4096).expansions(1_000_000).bytes(1_048_576)));
            var beforePreview = table.info();
            var preview = table.previewCbs(List.of(a.waiting(true), b.waiting(true)), cbs);
            require(
                    preview.status() == PathResultStatus.SUCCESS
                            && preview.schedules().size() == 2
                            && beforePreview.equals(table.info()),
                    "native CBS preview leaves the reservation table unchanged");
            var publishedCbs = table.publishPrepared(List.of(a.waiting(true), b.waiting(true)), cbs);
            require(
                    publishedCbs.status() == PathResultStatus.SUCCESS
                            && publishedCbs.schedules().equals(preview.schedules()),
                    "native CBS publishes the schedules returned by preview");
            var detour = PreparedReservation.of(
                    a.execution(),
                    a.observed(),
                    new MotionSchedule(
                            PathResultStatus.SUCCESS,
                            List.of(
                                    new TimedPoint(fromA, 0),
                                    new TimedPoint(new Vec3(-2, 3, 0), 1),
                                    new TimedPoint(new Vec3(2, 3, 0), 5),
                                    new TimedPoint(toA, 6),
                                    new TimedPoint(toA, 7)),
                            state(toA),
                            24));
            var catalogs = List.of(
                    new PreparedReservationCatalog(List.of(a, detour)), new PreparedReservationCatalog(List.of(b)));
            try (var token = sdk.cancellationToken()) {
                token.cancel();
                var cancelled = controlled(cbs, ExecutionControl.defaults().cancellation(token));
                var beforeCancellation = table.info();
                require(
                        table.previewCbs(List.of(a.waiting(true), b.waiting(true)), cancelled)
                                                .status()
                                        == PathResultStatus.CANCELLED
                                && table.publishCatalog(catalogs, cancelled)
                                                .recovery()
                                                .status()
                                        == PathResultStatus.CANCELLED
                                && beforeCancellation.equals(table.info()),
                        "shared cancellation reaches fixed and route-catalog CBS without publication");
                var expired = controlled(cbs, ExecutionControl.defaults().timeout(1e-300));
                require(
                        table.previewCatalog(catalogs, expired).recovery().status() == PathResultStatus.TIMED_OUT
                                && beforeCancellation.equals(table.info()),
                        "native CBS deadline starts at call entry");
            }
            var beforeCatalog = table.info();
            var catalogPreview = table.previewCatalog(catalogs, cbs);
            require(
                    catalogPreview.recovery().status() == PathResultStatus.SUCCESS
                            && catalogPreview.selectedRoutes().equals(List.of(1L, 0L))
                            && catalogPreview.metrics().totalArrivalSeconds() == 10
                            && catalogPreview.metrics().conflictWitnesses() > 0
                            && beforeCatalog.equals(table.info()),
                    "native route catalog pure selection");
            var catalogPublished = table.publishCatalog(catalogs, cbs);
            require(
                    catalogPublished.recovery().status() == PathResultStatus.SUCCESS
                            && catalogPublished.selectedRoutes().equals(catalogPreview.selectedRoutes())
                            && catalogPublished
                                    .recovery()
                                    .schedules()
                                    .equals(catalogPreview.recovery().schedules()),
                    "native route catalog exact publication parity");
            try (var budget = sdk.retainedMemoryBudget(1)) {
                var tinyCbs = ReservationRecoveryConfig.configure(c -> c.step(.25F)
                        .margin(0)
                        .steps(64)
                        .points(128)
                        .agents(2)
                        .hold(1)
                        .delay(true)
                        .cbs(s -> s.memory(budget)));
                var beforeBudget = table.info();
                var exhausted = table.publishPrepared(List.of(a.waiting(true), b.waiting(true)), tinyCbs);
                require(
                        exhausted.status() == PathResultStatus.BUDGET_EXCEEDED && beforeBudget.equals(table.info()),
                        "shared native CBS ledger refuses atomically");
            }
            var before = table.info();
            var invalid =
                    new MotionSchedule(PathResultStatus.SUCCESS, a.schedule().points(), state(fromA), 16);
            var refused = table.publishPrepared(
                    List.of(PreparedReservation.of(a.execution(), a.observed(), invalid)), config);
            require(
                    refused.status() == PathResultStatus.INVALID_REQUEST && before.equals(table.info()),
                    "bad terminal preserves table");
            try {
                foreign.publishPrepared(List.of(a), config);
                throw new AssertionError("foreign table accepted");
            } catch (IllegalArgumentException expected) {
                /* checked before mutation */
            }
        }
        System.out.println("Java prepared reservation contracts passed");
    }

    private static void require(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}

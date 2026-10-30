package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.coordination.MotionScheduleConfig;
import fr.vriege.rgn.navigation.coordination.ReservationConfig;
import fr.vriege.rgn.navigation.coordination.ReservationRequest;
import fr.vriege.rgn.navigation.coordination.ReservationStatus;
import fr.vriege.rgn.navigation.coordination.TimedPoint;
import fr.vriege.rgn.navigation.movement.MovementContinuationMember;
import fr.vriege.rgn.navigation.movement.MovementContinuationObservation;
import fr.vriege.rgn.navigation.movement.MovementContinuationStatus;
import fr.vriege.rgn.navigation.movement.MovementPredictionMode;
import fr.vriege.rgn.navigation.movement.MovementPreparationStatus;
import fr.vriege.rgn.navigation.movement.MovementState;
import fr.vriege.rgn.runtime.ExecutionControl;
import java.util.AbstractList;
import java.util.ArrayList;
import java.util.List;

/** FFM transports observations and commands; prediction/execution remain native. */
final class JavaMovementContinuationTest {
    private JavaMovementContinuationTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    static void run() {
        var sdk = RGN.loadDefault();
        var start = new Vec3(.5F, 1.5F, 1.5F);
        var fixed = MovementState.stationaryAt(new Vec3(.5F, 3.5F, 1.5F));
        var initial = MovementState.stationaryAt(start);
        float dt = .03125F;
        var schedule = new MotionScheduleConfig(0, dt, 2048, 0, Vec3.ZERO);
        var source = JavaMovementPreparationTest.source(sdk);
        try {
            var prepared = source.prepare(initial, List.of(MovementPredictionMode.TRACKING), schedule);
            try {
                try (var table = sdk.reservations(new ReservationConfig(2, 4096, dt, 0));
                        var budget = sdk.retainedMemoryBudget(1048576);
                        var zero = sdk.retainedMemoryBudget(0);
                        var token = sdk.cancellationToken()) {
                    check(prepared.info().status() == MovementPreparationStatus.SUCCESS, "native fixture forecast");
                    var forecast = prepared.forecast();
                    long ticks = forecast.steps() + 5;
                    double departure = 4 * (double) dt, horizon = (ticks + 1) * (double) dt;
                    var points = new ArrayList<TimedPoint>();
                    points.add(new TimedPoint(start, 0));
                    for (var point : forecast.points())
                        points.add(new TimedPoint(point.position(), departure + point.seconds()));
                    points.add(new TimedPoint(forecast.terminal().position(), horizon));
                    check(table.advance(1, 0) == ReservationStatus.SUCCESS, "table clock");
                    check(
                            table.reserveAll(
                                                    1,
                                                    List.of(
                                                            new ReservationRequest(11, .4F, points),
                                                            new ReservationRequest(
                                                                    22,
                                                                    .4F,
                                                                    List.of(
                                                                            new TimedPoint(fixed.position(), 0),
                                                                            new TimedPoint(
                                                                                    fixed.position(), horizon)))))
                                            .status()
                                    == ReservationStatus.SUCCESS,
                            "published independent occupations");
                    var members = List.of(
                            new MovementContinuationMember(11, 7, source, initial, .4F, Vec3.ZERO),
                            new MovementContinuationMember(22, 9, null, fixed, .4F, Vec3.ZERO));
                    try (var refused = table.continuation(
                            1, members, dt, ExecutionControl.defaults().memory(zero))) {
                        check(
                                refused.info().status() == MovementContinuationStatus.BUDGET_EXCEEDED
                                        && !refused.info().active(),
                                "zero owner admission");
                    }
                    token.cancel();
                    try (var refused = table.continuation(
                            1,
                            members,
                            dt,
                            ExecutionControl.defaults().memory(zero).cancellation(token))) {
                        check(
                                refused.info().status() == MovementContinuationStatus.CANCELLED,
                                "cancellation precedes memory refusal");
                    }
                    try (var owner = table.continuation(
                            1, members, dt, ExecutionControl.defaults().memory(budget))) {
                        check(
                                owner.info().status() == MovementContinuationStatus.READY
                                        && owner.info().controlled() == 1,
                                "owned capture");
                        try (var failed = table.continuation(
                                1, members, dt, ExecutionControl.defaults().memory(budget))) {
                            var broken = new AbstractList<MovementContinuationObservation>() {
                                @Override
                                public MovementContinuationObservation get(int index) {
                                    throw new IllegalStateException("observation copy failed");
                                }

                                @Override
                                public int size() {
                                    return 2;
                                }
                            };
                            boolean propagated = false;
                            try {
                                failed.step(broken);
                            } catch (IllegalStateException error) {
                                propagated = error.getMessage().equals("observation copy failed");
                            }
                            check(
                                    propagated
                                            && !failed.info().active()
                                            && failed.info().steps() == 0
                                            && failed.info().status() == MovementContinuationStatus.REVOKED,
                                    "Java transport exception revokes without a partial result");
                            check(owner.info().active(), "independent capture keeps its authorization");
                        }
                        source.close();
                        prepared.close();
                        long retained = budget.info().usedBytes();
                        check(retained > 0, "private controllers and frame workspace admitted");
                        var observations = List.of(
                                new MovementContinuationObservation(22, 9, fixed),
                                new MovementContinuationObservation(11, 7, initial));
                        var malformed = owner.step(List.of(observations.getFirst(), observations.getFirst()));
                        check(
                                malformed.info().status() == MovementContinuationStatus.INVALID_REQUEST
                                        && malformed.info().active()
                                        && malformed.steps().isEmpty()
                                        && owner.info().steps() == 0,
                                "malformed cohort publishes no prefix and can retry");
                        long waits = 0;
                        for (long tick = 0; tick < ticks; ++tick) {
                            check(
                                    table.advance(1, owner.info().nextSeconds()) == ReservationStatus.SUCCESS,
                                    "host clock");
                            var frame = owner.step(observations);
                            check(
                                    frame.info().status() == MovementContinuationStatus.SUCCESS
                                            && frame.info().steps() == tick + 1
                                            && frame.steps().size() == 2,
                                    "complete native group step");
                            var moving = frame.steps().getFirst();
                            var stationary = frame.steps().getLast();
                            check(
                                    moving.identity() == 11
                                            && moving.controlled()
                                            && moving.movement().valid()
                                            && stationary.identity() == 22
                                            && !stationary.controlled()
                                            && !stationary.movement().valid()
                                            && stationary.next().equals(fixed),
                                    "captured output order and fixed occupation");
                            observations = List.of(
                                    new MovementContinuationObservation(22, 9, stationary.next()),
                                    new MovementContinuationObservation(11, 7, moving.next()));
                            if (moving.waiting()) ++waits;
                            check(budget.info().usedBytes() == retained, "native frame buffers do not grow");
                            if (tick + 1 == ticks)
                                check(
                                        moving.movement().reachedPathEnd()
                                                && moving.next()
                                                        .position()
                                                        .equals(forecast.terminal()
                                                                .position()),
                                        "native forecast completion");
                        }
                        check(waits >= 4, "real delayed departure survives FFM");
                        owner.revoke();
                        var revoked = owner.step(observations);
                        check(
                                revoked.info().status() == MovementContinuationStatus.REVOKED
                                        && revoked.steps().isEmpty()
                                        && !revoked.info().active(),
                                "revoke keeps outputs empty");
                    }
                    check(budget.info().usedBytes() == 0, "all native owner credits released");
                    double base = Math.scalb(1., 50);
                    check(table.advance(2, base) == ReservationStatus.SUCCESS, "late absolute clock");
                    check(
                            table.reserve(
                                                    2,
                                                    22,
                                                    .4F,
                                                    List.of(
                                                            new TimedPoint(fixed.position(), base),
                                                            new TimedPoint(fixed.position(), base + .5)))
                                            .status()
                                    == ReservationStatus.SUCCESS,
                            "late fixed occupation");
                    try (var late = table.continuation(
                            2,
                            List.of(new MovementContinuationMember(22, 9, null, fixed, .4F, Vec3.ZERO)),
                            .3F,
                            ExecutionControl.defaults().memory(budget))) {
                        var refused = late.step(List.of(new MovementContinuationObservation(22, 9, fixed)));
                        check(
                                refused.info().status() == MovementContinuationStatus.UNSUPPORTED_CAPABILITY
                                        && !refused.info().active()
                                        && refused.info().steps() == 0
                                        && refused.steps().isEmpty(),
                                "rounded absolute interval is refused without a frame or output");
                    }
                    check(budget.info().usedBytes() == 0, "late clock refusal releases its owner");
                }
            } finally {
                prepared.close();
            }
        } finally {
            source.close();
        }
    }
}

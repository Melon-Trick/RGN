// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.steering;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Optional;
import java.util.function.BiFunction;
import java.util.function.Function;
import java.util.function.Supplier;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSteeringOwnedTarget;
import rgn.internal.ffm.RgnSteeringTargetDiagnostics;
import rgn.internal.ffm.RgnSteeringTargetMotion;
import rgn.internal.ffm.RgnSteeringTargetReport;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.motion.steering.Steering.Target;
import rgn.motion.steering.Steering.TargetMotion;
import rgn.motion.steering.Steering.TimeModel;
import rgn.motion.steering.SteeringTargets.Outcome;

/** Shared bounded target adaptation; never retains an arena, query or native snapshot. */
public final class TargetWire {
    private TargetWire() {}

    public static Target readTarget(MemorySegment target) {
        var point = GeometryWire.point(RgnSteeringOwnedTarget.position(target));
        if (RgnSteeringOwnedTarget.hasMotion(target) == 0) {
            return new Target(point, null);
        }
        var motion = RgnSteeringOwnedTarget.motion(target);
        var model =
            RgnSteeringTargetMotion.timeModel(motion) == RgnNative.rgnSteeringInstantaneousTarget()
            ? TimeModel.INSTANTANEOUS
            : TimeModel.LINEAR;
        return new Target(point,
            new TargetMotion(GeometryWire.point(RgnSteeringTargetMotion.velocity(motion)),
                GeometryWire.revision(RgnSteeringTargetMotion.frame(motion)),
                GeometryWire.revision(RgnSteeringTargetMotion.observation(motion)),
                RgnSteeringTargetMotion.sampledAt(motion),
                RgnSteeringTargetMotion.validUntil(motion), model));
    }

    public static Outcome<Target> targetOutcome(
        int status, MemorySegment output, SteeringWire wire) {
        return outcome(status, RgnSteeringTargetReport.diagnostics(output), wire,
            () -> readTarget(RgnSteeringTargetReport.target(output)));
    }

    public static <T> Outcome<T> outcome(
        int status, MemorySegment diagnostics, SteeringWire wire, Supplier<T> read) {
        return new Outcome<>(NativeStatus.decode(status),
            SteeringWire.issue(RgnSteeringTargetDiagnostics.issue(diagnostics)),
            RgnSteeringTargetDiagnostics.hasTarget(diagnostics) == 0 ? Optional.empty()
                                                                     : Optional.of(read.get()),
            RgnSteeringTargetDiagnostics.work(diagnostics), wire.used(),
            RgnSteeringTargetDiagnostics.conversionPeakBytes(diagnostics));
    }

    public static <T> Outcome<T> resolve(
        long maximumWireBytes, Function<SteeringWire, Outcome<T>> operation) {
        return withWire(maximumWireBytes, operation, TargetWire::refusal);
    }

    public static <T> T withWire(long maximumWireBytes, Function<SteeringWire, T> operation,
        BiFunction<SteeringWire.Failure, Long, T> onFailure) {
        try (var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, maximumWireBytes, 0);
            try {
                return operation.apply(wire);
            } catch (SteeringWire.Failure failure) {
                return onFailure.apply(failure, wire.used());
            }
        }
    }

    public static <T> Outcome<T> refusal(SteeringWire.Failure failure, long used) {
        return new Outcome<>(failure.status, failure.issue, Optional.empty(), 0, used, 0);
    }
}

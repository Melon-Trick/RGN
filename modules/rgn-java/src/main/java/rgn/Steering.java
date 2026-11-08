// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.io.IOException;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.nio.file.Path;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSteeringReport;
import rgn.internal.ffm.RgnSteeringTerm;

/** Synchronous native velocity preferences for an observation supplied by the host. */
public final class Steering {
    public record Epoch(Revision frame, double time) {}

    public enum TimeModel { LINEAR, INSTANTANEOUS }

    public record TargetMotion(Vec3 velocity, Revision frame, Revision observation,
                               double sampledAt, double validUntil, TimeModel timeModel) {}

    /** A null motion denotes a point already expressed at the evaluation epoch. */
    public record Target(Vec3 position, TargetMotion motion) {}

    public record Term(String strategy, Target target, double weight) {}

    public record PredictionSettings(double maximumTime, OptionalDouble maximumAcceleration) {}

    public record RangeSettings(double minimumDistance, double preferredDistance,
                                double maximumDistance, double responseTime) {}

    public record FacingSettings(double responseTime, double maximumSpeed, double maximumAcceleration) {}

    /** Null prediction, range or facing settings disable that block. All limits are literal. */
    public record Settings(double maximumSpeed, double maximumAcceleration,
                           double arrivalRadius, double slowingRadius, OptionalDouble fleeDistance,
                           PredictionSettings prediction, RangeSettings range,
                           OptionalDouble tangentialSpeed, FacingSettings facing) {}

    public record Limits(long maximumTerms, long maximumKeyBytes, long maximumWireBytes,
                         long maximumConversionBytes, long maximumScratchBytes, long work) {
        public Limits {
            if (maximumTerms < 0 || maximumKeyBytes < 0 || maximumWireBytes < 0
                || maximumConversionBytes < 0 || maximumScratchBytes < 0 || work < 0) {
                throw new IllegalArgumentException("Steering limits must be nonnegative");
            }
        }
    }

    /** A null epoch is allowed for static targets without orientation observations. */
    public record Input(State observed, Revision configuration, Epoch epoch,
                        double interval, Settings settings, Limits limits) {}

    /** A null up hint leaves the host's roll unspecified. */
    public record FacingObservation(Vec3 forward, Vec3 angularVelocity, Epoch epoch, Vec3 upHint) {}

    public record Displacement(Vec3 displacement, double horizon, Epoch epoch) {}

    /** Except for strategy, nullable fields are populated as required by the chosen strategy. */
    public record Facing(String strategy, FacingObservation observed, Vec3 planeNormal, Vec3 reversalAxis,
                         Target target, Displacement prediction) {}

    /** Null axis keys and null facing mean that the corresponding axis is absent. */
    public record Composition(Target target, String radial, String tangential, Vec3 tangentNormal, Facing facing) {}

    public enum Issue {
        NONE(RgnNative.rgnSteeringNoIssue()),
        INVALID_INPUT(RgnNative.rgnSteeringInvalidInput()),
        INVALID_SETTINGS(RgnNative.rgnSteeringInvalidSettings()),
        UNKNOWN_STRATEGY(RgnNative.rgnSteeringUnknownStrategy()),
        TERM_LIMIT(RgnNative.rgnSteeringTermLimit()),
        MISSING_TARGET_MOTION(RgnNative.rgnSteeringMissingTargetMotion()),
        STALE_TARGET(RgnNative.rgnSteeringStaleTarget()),
        INCOMPATIBLE_FRAME(RgnNative.rgnSteeringIncompatibleFrame()),
        INCOMPATIBLE_INTERVAL(RgnNative.rgnSteeringIncompatibleInterval()),
        UNDEFINED_DIRECTION(RgnNative.rgnSteeringUndefinedDirection()),
        MISSING_PLANE(RgnNative.rgnSteeringMissingPlane()),
        MISSING_FACING_OBSERVATION(RgnNative.rgnSteeringMissingFacingObservation()),
        STALE_FACING(RgnNative.rgnSteeringStaleFacing()),
        INCOMPATIBLE_AXIS(RgnNative.rgnSteeringIncompatibleAxis()),
        MISSING_DISPLACEMENT(RgnNative.rgnSteeringMissingDisplacement()),
        STALE_DISPLACEMENT(RgnNative.rgnSteeringStaleDisplacement()),
        PREDICTION_HORIZON_EXCEEDED(RgnNative.rgnSteeringPredictionHorizonExceeded()),
        OTHER(RgnNative.rgnSteeringOtherIssue());

        private static final Issue[] WIRE = new Issue[values().length];
        static {
            for (var issue : values()) {
                WIRE[issue.wire] = issue;
            }
        }

        private final int wire;

        Issue(int wire) {
            this.wire = wire;
        }

        static Issue fromWire(int wire) {
            return wire >= 0 && wire < WIRE.length ? WIRE[wire] : OTHER;
        }
    }

    /** Vectors are preferences in world units and radians per host time unit. */
    public record Report(Status status, Issue issue, Optional<Vec3> velocity, Optional<Vec3> angularVelocity,
                         Optional<Revision> configuration, Optional<Epoch> epoch,
                         long work, long wireBytes, long conversionPeakBytes, long scratchPeakBytes) {}

    private Steering() {}

    public static Steering load(Path path) throws IOException {
        GroundPlanner.loadLibrary(path);
        return new Steering();
    }

    /** Terms and observations must remain coherent throughout this synchronous call. */
    public Report evaluate(Input input, List<Term> terms) {
        Objects.requireNonNull(terms);
        int count = terms.size();
        if (count > input.limits().maximumTerms()) {
            return refusal(Status.MEMORY_LIMIT, Issue.TERM_LIMIT, 0);
        }
        return call(input, (wire, request, output) -> {
            var nativeTerms = count == 0 ? MemorySegment.NULL : RgnSteeringTerm.allocateArray(count, wire);
            int index = 0;
            for (var term : terms) {
                if (index >= count) {
                    return RgnNative.rgnInvalid();
                }
                wire.writeTerm(RgnSteeringTerm.asSlice(nativeTerms, index++), term);
            }
            if (index != count) {
                return RgnNative.rgnInvalid();
            }
            return RgnNative.rgnSteeringEvaluate(request, nativeTerms, count, output);
        });
    }

    public Report compose(Input input, Composition composition) {
        Objects.requireNonNull(composition);
        return call(input, (wire, request, output) ->
            RgnNative.rgnSteeringCompose(request, wire.composition(composition), output));
    }

    private interface NativeCall {
        int run(SteeringWire wire, MemorySegment input, MemorySegment output);
    }

    private static Report call(Input input, NativeCall operation) {
        try (var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, input.limits());
            try {
                var request = wire.input(input);
                var result = RgnSteeringReport.allocate(wire);
                var status = Status.fromWire(operation.run(wire, request, result));
                return SteeringWire.report(status, result, wire.used());
            } catch (SteeringWire.Failure failure) {
                return refusal(failure.status, failure.issue, wire.used());
            }
        }
    }

    private static Report refusal(Status status, Issue issue, long wireBytes) {
        return new Report(status, issue, Optional.empty(), Optional.empty(), Optional.empty(),
            Optional.empty(), 0, wireBytes, 0, 0);
    }
}

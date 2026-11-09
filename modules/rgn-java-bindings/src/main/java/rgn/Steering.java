// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.io.IOException;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.function.Function;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSteeringReport;
import rgn.internal.ffm.RgnSteeringExtendedReport;
import rgn.internal.ffm.RgnSteeringSelectionReport;
import rgn.internal.ffm.RgnSteeringTerm;
import rgn.internal.runtime.NativeLibrary;
import rgn.internal.transport.NativeStatus;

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

    /** Gains in inverse host time squared and inverse host time, with an optional distance in host units. */
    public record SpringSettings(double stiffness, double damping, double maximumInterval,
                                 OptionalDouble preferredDistance) {
        public SpringSettings {
            Objects.requireNonNull(preferredDistance);
        }
    }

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

    public sealed interface DriveTarget permits Direction, Velocity, DirectedAcceleration, Acceleration, Brake, Coast {}

    public record Direction(Vec3 direction, double speed) implements DriveTarget {}
    public record Velocity(Vec3 velocity) implements DriveTarget {}
    public record DirectedAcceleration(Vec3 direction, double magnitude) implements DriveTarget {}
    public record Acceleration(Vec3 acceleration) implements DriveTarget {}
    public record Brake(double deceleration) implements DriveTarget {}
    public record Coast() implements DriveTarget {}

    public record Drive(String strategy, Epoch epoch, DriveTarget target) {}

    public record PlaneCorrection(String strategy, Vec3 origin, Vec3 normal, double signedDistance, Epoch epoch) {}

    public record NormalVelocity(Vec3 normal, double signedSpeed, Epoch epoch) {}

    public sealed interface FacingTarget permits AttitudeTarget, AngularVelocityTarget {}

    public record AttitudeTarget(FacingObservation observation) implements FacingTarget {}

    /** World axes in radians per host time unit. */
    public record AngularVelocityTarget(Vec3 velocity, Epoch epoch) implements FacingTarget {}

    public record RadiusProgram(Epoch begin, double endTime, double initialRadius, double finalRadius) {}

    public record Ellipse(Vec3 firstAxis, double firstRadius, double secondRadius) {}

    /** Local axes are forward, left and up. Velocities use world axes. */
    public record Frame(Vec3 origin, Vec3 forward, Vec3 upHint, Vec3 linearVelocity, Vec3 angularVelocity,
                        Epoch epoch, Revision observation) {}

    /** With a frame, the plane normal and ellipse axis are expressed in its local basis. */
    public record Orbit(Vec3 planeNormal, RadiusProgram radius, Ellipse ellipse, Frame frame) {}

    public record Lead(Vec3 acceleration, double anticipation, double modelUntil) {}

    public record CompositionSettings(OptionalDouble planeResponseTime, OptionalDouble rendezvousResponseTime) {}

    /** Nullable components are absent. The common axes and settings are required. */
    public record ExtendedComposition(Composition axes, String linear, PlaneCorrection normal, Drive drive,
                                      OptionalDouble terminalSpeedLimit, NormalVelocity normalVelocity, Orbit orbit,
                                      Lead lead, FacingTarget facingTarget, CompositionSettings settings) {}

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
        OTHER(RgnNative.rgnSteeringOtherIssue()),
        NO_INTERCEPTION(RgnNative.rgnSteeringNoInterception()),
        TRAIL_SAMPLE_LIMIT(RgnNative.rgnSteeringTrailSampleLimit()),
        DISCONTINUOUS_TRAIL(RgnNative.rgnSteeringDiscontinuousTrail()),
        INSUFFICIENT_TRAIL(RgnNative.rgnSteeringInsufficientTrail()),
        MISSING_REGION_CANDIDATE(RgnNative.rgnSteeringMissingRegionCandidate()),
        MISSING_FIELD_SAMPLE(RgnNative.rgnSteeringMissingFieldSample());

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

    /** Passive translation requests no driven linear preference. The optional bound uses world units. */
    public record ExtendedReport(Report preference, boolean passiveTranslation, OptionalDouble terminalSpeedLimit) {}

    public enum SupportCondition { ANY, PRESENT, ABSENT }

    /** Support and the inclusive speed bound must both match when supplied. */
    public record Condition(SupportCondition support, OptionalDouble maximumSpeed) {
        public Condition {
            Objects.requireNonNull(support);
            Objects.requireNonNull(maximumSpeed);
        }
    }

    public record Branch(Condition condition, ExtendedComposition composition) {
        public Branch {
            Objects.requireNonNull(condition);
            Objects.requireNonNull(composition);
        }
    }

    /** Ordered branches evaluated synchronously against one observation. */
    public record Selection(List<Branch> branches, ExtendedComposition fallback, long maximumConditions) {
        public Selection {
            if (maximumConditions < 0 || branches.size() > maximumConditions) {
                throw new IllegalArgumentException("Steering condition count exceeds its limit");
            }
            branches = List.copyOf(branches);
            Objects.requireNonNull(fallback);
        }
    }

    public static final class SelectionBuilder {
        private final long maximumConditions;
        private final List<Branch> branches = new ArrayList<>();

        private SelectionBuilder(long maximumConditions) {
            if (maximumConditions < 0) {
                throw new IllegalArgumentException("Steering condition limit must be nonnegative");
            }
            this.maximumConditions = maximumConditions;
        }

        public SelectionBuilder when(Condition condition, ExtendedComposition composition) {
            if (branches.size() >= maximumConditions) {
                throw new IllegalArgumentException("Steering condition count exceeds its limit");
            }
            branches.add(new Branch(condition, composition));
            return this;
        }

        public Selection otherwise(ExtendedComposition composition) {
            return new Selection(branches, composition, maximumConditions);
        }
    }

    public static SelectionBuilder selection(long maximumConditions) {
        return new SelectionBuilder(maximumConditions);
    }

    public record SelectionReport(ExtendedReport selected, OptionalLong branch) {}

    private Steering() {}

    private static final SteeringTargets TARGETS = new SteeringTargets();

    public static Steering load(Path path) throws IOException {
        NativeLibrary.load(path);
        return new Steering();
    }

    /** Resolve observations into targets accepted by the native steering composition. */
    public SteeringTargets targets() {
        return TARGETS;
    }

    /** Prepare one host-described, physically checked phase under the execution protocol. */
    public SteeringPhase.Preparation preparePhase(SteeringPhase.Request request, SteeringPhase.Host host) {
        return SteeringPhase.prepare(request, host);
    }

    /** Prepare a phase whose endpoint may retain authority under a certified host fallback. */
    public SteeringPhase.Preparation prepareRetainedPhase(SteeringPhase.Request request, SteeringPhase.Host host,
                                                           SteeringPhase.Boundary boundary) {
        return SteeringPhase.prepare(request, host, Objects.requireNonNull(boundary));
    }

    /** Terms and observations must remain coherent throughout this synchronous call. */
    public Report evaluate(Input input, List<Term> terms) {
        return evaluateTerms(input, terms, null);
    }

    public Report evaluate(Input input, List<Term> terms, SpringSettings spring) {
        return evaluateTerms(input, terms, Objects.requireNonNull(spring));
    }

    private Report evaluateTerms(Input input, List<Term> terms, SpringSettings spring) {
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
            return spring == null ? RgnNative.rgnSteeringEvaluate(request, nativeTerms, count, output)
                : RgnNative.rgnSteeringEvaluateWithSpring(request, nativeTerms, count, wire.springSettings(spring), output);
        });
    }

    public Report compose(Input input, Composition composition) {
        Objects.requireNonNull(composition);
        return call(input, (wire, request, output) ->
            RgnNative.rgnSteeringCompose(request, wire.composition(composition), output));
    }

    public ExtendedReport composeExtended(Input input, ExtendedComposition composition) {
        Objects.requireNonNull(composition);
        return withWire(input, (wire, request) -> {
            var output = RgnSteeringExtendedReport.allocate(wire);
            var status = NativeStatus.decode(RgnNative.rgnSteeringComposeExtended(request,
                wire.extendedComposition(composition), output));
            return readExtended(status, output, wire.used());
        }, failure -> new ExtendedReport(failure, false, OptionalDouble.empty()));
    }

    static ExtendedReport composeRecipe(MemorySegment recipe, Input input,
                                         ExtendedComposition observations, SpringSettings spring) {
        Objects.requireNonNull(observations);
        return withWire(input, (wire, request) -> {
            var output = RgnSteeringExtendedReport.allocate(wire);
            var status = NativeStatus.decode(RgnNative.rgnSteeringRecipeCompose(recipe, request,
                wire.extendedComposition(observations),
                spring == null ? MemorySegment.NULL : wire.springSettings(spring), output));
            return readExtended(status, output, wire.used());
        }, failure -> new ExtendedReport(failure, false, OptionalDouble.empty()), true);
    }

    public ExtendedReport composeExtended(Input input, ExtendedComposition composition, SpringSettings spring) {
        Objects.requireNonNull(composition);
        Objects.requireNonNull(spring);
        return composeSelection(input, (wire, request, output) -> RgnNative.rgnSteeringComposeWithSpring(request,
            wire.springRequest(spring, wire.extendedComposition(composition), MemorySegment.NULL, MemorySegment.NULL),
            output)).selected();
    }

    /** Evaluate one selected composition. The fallback index equals the branch count. */
    public SelectionReport composeSelection(Input input, Selection selection) {
        Objects.requireNonNull(selection);
        return composeSelection(input, (wire, request, output) ->
            RgnNative.rgnSteeringComposeSelection(request, wire.selection(selection), output));
    }

    public SelectionReport composeSelection(Input input, Selection selection, SpringSettings spring) {
        Objects.requireNonNull(selection);
        Objects.requireNonNull(spring);
        return composeSelection(input, (wire, request, output) -> RgnNative.rgnSteeringComposeWithSpring(request,
            wire.springRequest(spring, MemorySegment.NULL, wire.selection(selection), MemorySegment.NULL), output));
    }

    public SelectionReport composeGuards(Input input, SteeringGuard.Selection selection) {
        Objects.requireNonNull(selection);
        return composeSelection(input, (wire, request, output) ->
            RgnNative.rgnSteeringComposeGuardSelection(request, wire.guardSelection(selection, input.limits().work()), output));
    }

    public SelectionReport composeGuards(Input input, SteeringGuard.Selection selection, SpringSettings spring) {
        Objects.requireNonNull(selection);
        Objects.requireNonNull(spring);
        return composeSelection(input, (wire, request, output) -> RgnNative.rgnSteeringComposeWithSpring(request,
            wire.springRequest(spring, MemorySegment.NULL, MemorySegment.NULL,
                wire.guardSelection(selection, input.limits().work())), output));
    }

    private static SelectionReport composeSelection(Input input, NativeCall operation) {
        return withWire(input, (wire, request) -> {
            var output = RgnSteeringSelectionReport.allocate(wire);
            var status = NativeStatus.decode(operation.run(wire, request, output));
            return new SelectionReport(readExtended(status, RgnSteeringSelectionReport.selected(output), wire.used()),
                RgnSteeringSelectionReport.hasBranch(output) == 0 ? OptionalLong.empty()
                    : OptionalLong.of(RgnSteeringSelectionReport.branch(output)));
        }, failure -> new SelectionReport(new ExtendedReport(failure, false, OptionalDouble.empty()),
            OptionalLong.empty()));
    }

    static ExtendedReport readExtended(Status status, MemorySegment output, long wireBytes) {
        return new ExtendedReport(SteeringWire.report(status, RgnSteeringExtendedReport.preference(output), wireBytes),
            RgnSteeringExtendedReport.passiveTranslation(output) != 0,
            RgnSteeringExtendedReport.hasTerminalSpeedLimit(output) == 0 ? OptionalDouble.empty()
                : OptionalDouble.of(RgnSteeringExtendedReport.terminalSpeedLimit(output)));
    }

    private interface NativeCall {
        int run(SteeringWire wire, MemorySegment input, MemorySegment output);
    }

    private static Report call(Input input, NativeCall operation) {
        return withWire(input, (wire, request) -> {
            var result = RgnSteeringReport.allocate(wire);
            var status = NativeStatus.decode(operation.run(wire, request, result));
            return SteeringWire.report(status, result, wire.used());
        }, Function.identity());
    }

    private interface WireCall<T> {
        T run(SteeringWire wire, MemorySegment input);
    }

    private static <T> T withWire(Input input, WireCall<T> operation, Function<Report, T> onFailure) {
        return withWire(input, operation, onFailure, false);
    }

    private static <T> T withWire(Input input, WireCall<T> operation, Function<Report, T> onFailure,
                                   boolean recipeKeys) {
        try (var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, input.limits(), recipeKeys);
            try {
                return operation.run(wire, wire.input(input));
            } catch (SteeringWire.Failure failure) {
                return onFailure.apply(refusal(failure.status, failure.issue, wire.used()));
            }
        }
    }

    private static Report refusal(Status status, Issue issue, long wireBytes) {
        return new Report(status, issue, Optional.empty(), Optional.empty(), Optional.empty(),
            Optional.empty(), 0, wireBytes, 0, 0);
    }
}

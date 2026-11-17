// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.steering;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import rgn.geometry.Vec3;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.support.NativeOwner;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringAlgorithm;
import rgn.motion.steering.SteeringRegistry.Axis;
import rgn.movement.State;
import rgn.navigation.configuration.NavigationSections.SteeringSettings;
import rgn.support.Revision;
import rgn.support.Status;

/** Actual native registry and preference service. Public factory/DSL cutover remains open.
 * Setup bytes count logical string/function/dispatch descriptors and UTF-8 keys. Standard
 * tree/closure/control allocations, VM and host payloads are separate; entry/key caps bound
 * their growth. Conversion and owner controls have separate caps. */
public final class NativeRegistry extends NativeOwner {
    public enum Detail {
        READY,
        INVALID_INPUT,
        INVALID_SETTINGS,
        UNKNOWN_STRATEGY,
        TERM_LIMIT,
        WORK_LIMIT,
        MEMORY_LIMIT,
        ALLOCATION_FAILURE,
        CALLBACK_FAILURE,
        NUMERIC_RANGE,
        MISSING_TARGET_MOTION,
        STALE_TARGET,
        INCOMPATIBLE_FRAME,
        INCOMPATIBLE_INTERVAL,
        UNDEFINED_DIRECTION,
        MISSING_PLANE,
        MISSING_FACING_OBSERVATION,
        STALE_FACING,
        INCOMPATIBLE_AXIS,
        MISSING_DISPLACEMENT_PREDICTION,
        STALE_DISPLACEMENT_PREDICTION,
        PREDICTION_HORIZON_EXCEEDED,
        MISSING_REGION_CANDIDATE,
        MISSING_FORMATION_TARGET,
        MISSING_FIELD_SAMPLE,
        NO_INTERCEPTION,
        TRAIL_SAMPLE_LIMIT,
        DISCONTINUOUS_TRAIL,
        INSUFFICIENT_TRAIL
    }
    public record
        Setup(long maximumStrategies, long maximumKeyBytes, long maximumBytes, long conversionBytes,
              long callbackBytes, long work, long maximumHandleBytes) {
        public Setup {
            nonnegative(maximumStrategies, maximumKeyBytes, maximumBytes, conversionBytes,
                        callbackBytes, work, maximumHandleBytes);
        }
    }
    public record Limits(long maximumEntries, long maximumKeyBytes, long conversionBytes,
                         long scratchBytes, long work, long maximumInputBytes) {
        /** Existing native callers have no additional logical-input cap beyond their PMR. */
        public Limits(long maximumEntries, long maximumKeyBytes, long conversionBytes,
                      long scratchBytes, long work) {
            this(maximumEntries, maximumKeyBytes, conversionBytes, scratchBytes, work,
                 Long.MAX_VALUE);
        }
        public Limits {
            nonnegative(maximumEntries, maximumKeyBytes, conversionBytes, scratchBytes, work,
                        maximumInputBytes);
        }
    }
    public record Report(Status status, long strategies, long keyBytes, long logicalBytes,
                         long work, long conversionPeakBytes, long handleBytes, long controlBytes) {
    }
    public record Build(Report report, Optional<NativeRegistry> registry) {}
    public record Input(State observed, double interval, Optional<Steering.Epoch> epoch,
                        SteeringSettings settings, Optional<Revision> configuration,
                        boolean observationSettings, SteeringGuard.Target guardTarget) {
        public Input(State observed, double interval, Optional<Steering.Epoch> epoch,
                     SteeringSettings settings, Optional<Revision> configuration,
                     boolean observationSettings) {
            this(observed, interval, epoch, settings, configuration, observationSettings, null);
        }
        public Input(State observed, double interval, Optional<Steering.Epoch> epoch,
                     SteeringSettings settings) {
            this(observed, interval, epoch, settings, Optional.empty(), false);
        }
        public Input {
            Objects.requireNonNull(observed);
            Objects.requireNonNull(epoch);
            Objects.requireNonNull(settings);
            Objects.requireNonNull(configuration);
        }
    }
    /** Native preference only. Wrapper conversion/dispatch counters belong to their caller. */
    public record Preference(Status status, Detail detail, Steering.Issue issue,
                             Optional<Vec3> velocity, Optional<Vec3> angularVelocity,
                             boolean passiveTranslation, OptionalDouble terminalSpeedLimit,
                             OptionalLong branch, Optional<Revision> configuration,
                             Optional<Steering.Epoch> epoch, Optional<Statistics> statistics) {}
    public record
        Evaluation(Status status, Detail detail, Steering.Issue issue, Optional<Vec3> velocity,
                   Optional<Vec3> angularVelocity, boolean passiveTranslation,
                   OptionalDouble terminalSpeedLimit, OptionalLong branch,
                   Optional<Revision> configuration, Optional<Steering.Epoch> epoch, long work,
                   long conversionPeakBytes, long scratchPeakBytes, long inputBytes,
                   Optional<Statistics> statistics, Optional<Throwable> failure) {
        public Evaluation(Preference value, long work, long conversionPeakBytes,
                          long scratchPeakBytes, long inputBytes, Optional<Throwable> failure) {
            this(value.status(), value.detail(), value.issue(), value.velocity(),
                 value.angularVelocity(), value.passiveTranslation(), value.terminalSpeedLimit(),
                 value.branch(), value.configuration(), value.epoch(), work, conversionPeakBytes,
                 scratchPeakBytes, inputBytes, value.statistics(), failure);
        }
    }
    public record Statistics(long work, long peakBytes) {}
    private NativeRegistry(long handle) { super(handle); }
    private static void nonnegative(long... values) {
        for (long value : values)
            if (value < 0)
                throw new IllegalArgumentException("Negative steering limit");
    }
    public static RegistryControls controls() { return controlsValue(); }
    public static Build create(Setup limits) { return createValue(Objects.requireNonNull(limits)); }
    public Build share(long maximumHandleBytes) {
        nonnegative(maximumHandleBytes);
        long handle = enter();
        try {
            return shareValue(handle, maximumHandleBytes);
        } finally {
            leave();
        }
    }
    public Report add(String key, Axis axis, SteeringAlgorithm algorithm,
                      SteeringAlgorithm.Validator validator) {
        Objects.requireNonNull(key);
        Objects.requireNonNull(axis);
        Objects.requireNonNull(algorithm);
        long handle = enter();
        try {
            return addValue(handle, key, axis, algorithm, validator);
        } finally {
            leave();
        }
    }
    public Report inspect() {
        long handle = enter();
        try {
            return inspectValue(handle);
        } finally {
            leave();
        }
    }
    public Evaluation evaluate(Input input, List<Steering.Term> terms, Limits limits) {
        Objects.requireNonNull(input);
        Objects.requireNonNull(terms);
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return evaluateValue(handle, input, terms, limits);
        } finally {
            leave();
        }
    }
    public Evaluation compose(Input input, Steering.ExtendedComposition composition,
                              Limits limits) {
        Objects.requireNonNull(input);
        Objects.requireNonNull(composition);
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return composeValue(handle, input, composition, limits);
        } finally {
            leave();
        }
    }
    public static ChoiceControls choiceControls() { return choiceControlsValue(); }
    /** Same native recipe bind/registry compose, without a fabricated profile. */
    public static Evaluation composeBuiltin(NativeChoice choice, Input input,
                                            Steering.ExtendedComposition value,
                                            SteeringProgram.ObservationSource source, Limits limits,
                                            long maximumSourceBytes) {
        Objects.requireNonNull(choice).checkOpen();
        Objects.requireNonNull(input);
        Objects.requireNonNull(limits);
        nonnegative(maximumSourceBytes);
        return choiceValue(0, choice, input, value, source, limits, maximumSourceBytes);
    }
    public Evaluation compose(NativeChoice choice, Input input, Steering.ExtendedComposition value,
                              Limits limits) {
        return composeChoice(choice, input, Objects.requireNonNull(value), null, limits, 0);
    }
    /** Native guard selection acquires only the selected public observation source. */
    public Evaluation compose(NativeChoice choice, Input input,
                              SteeringProgram.ObservationSource source, Limits limits,
                              long maximumSourceBytes) {
        return composeChoice(choice, input, null, Objects.requireNonNull(source), limits,
                             maximumSourceBytes);
    }
    private Evaluation composeChoice(NativeChoice choice, Input input,
                                     Steering.ExtendedComposition value,
                                     SteeringProgram.ObservationSource source, Limits limits,
                                     long maximumSourceBytes) {
        Objects.requireNonNull(choice);
        Objects.requireNonNull(input);
        Objects.requireNonNull(limits);
        nonnegative(maximumSourceBytes);
        long handle = enter();
        try {
            return choiceValue(handle, choice, input, value, source, limits, maximumSourceBytes);
        } finally {
            leave();
        }
    }
    public Evaluation steer(NativeProfile profile, State observed, double interval,
                            Optional<Steering.Epoch> epoch, List<Steering.Term> terms,
                            Limits limits) {
        Objects.requireNonNull(profile);
        Objects.requireNonNull(observed);
        Objects.requireNonNull(epoch);
        Objects.requireNonNull(terms);
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return profileValue(handle, profile, observed, interval, epoch, terms, limits, false);
        } finally {
            leave();
        }
    }
    /** A single input for a direct/recipe profile, complete choice table for a program. */
    public Evaluation composeSteering(NativeProfile profile, State observed, double interval,
                                      Optional<Steering.Epoch> epoch,
                                      List<Steering.ExtendedComposition> observations,
                                      Limits limits) {
        Objects.requireNonNull(profile);
        Objects.requireNonNull(observed);
        Objects.requireNonNull(epoch);
        Objects.requireNonNull(observations);
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return profileValue(handle, profile, observed, interval, epoch, observations, limits,
                                true);
        } finally {
            leave();
        }
    }
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    private static native ChoiceControls choiceControlsValue();
    private static native RegistryControls controlsValue();
    private static native Evaluation choiceValue(long handle, NativeChoice choice, Input input,
                                                 Steering.ExtendedComposition value,
                                                 SteeringProgram.ObservationSource source,
                                                 Limits limits, long maximumSourceBytes);
    private static native Build createValue(Setup limits);
    private static native Build shareValue(long handle, long maximumHandleBytes);
    private static native Report addValue(long handle, String key, Axis axis,
                                          SteeringAlgorithm algorithm,
                                          SteeringAlgorithm.Validator validator);
    private static native Report inspectValue(long handle);
    private static native Evaluation evaluateValue(long handle, Input input,
                                                   List<Steering.Term> terms, Limits limits);
    private static native Evaluation composeValue(long handle, Input input,
                                                  Steering.ExtendedComposition composition,
                                                  Limits limits);
    private static native Evaluation profileValue(long handle, NativeProfile profile,
                                                  State observed, double interval,
                                                  Optional<Steering.Epoch> epoch, List<?> inputs,
                                                  Limits limits, boolean compose);
    private static native void destroyValue(long handle);
}

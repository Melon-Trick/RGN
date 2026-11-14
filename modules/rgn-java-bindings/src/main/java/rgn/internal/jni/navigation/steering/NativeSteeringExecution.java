// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.steering;

import java.util.Objects;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.steering.NativeInputs;
import rgn.internal.jni.motion.steering.NativeRegistry;
import rgn.internal.jni.motion.avoidance.NativeAvoidance;
import rgn.internal.jni.movement.NativeEngagement;
import rgn.internal.jni.navigation.execution.NativeExecution;
import rgn.internal.jni.navigation.execution.NativeStop;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.support.NativeOwner;
import rgn.movement.MovementModel;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.MovementWorld;
import rgn.movement.Observation;
import rgn.support.Revision;
import rgn.support.Status;

/** Real local steering authority. Preparation has no host effects; commands require receipts.
 * The public factory/DSL cutover remains part of the complete migration. */
public final class NativeSteeringExecution extends NativeOwner implements NativeExecution.Owner {
    public record Limits(long work, long maximumBytes, long maximumHandleBytes) {
        public Limits {
            if (work < 0 || maximumBytes < 0 || maximumHandleBytes < 0)
                throw new IllegalArgumentException("Negative steering owner limit");
        }
    }
    public record Attempt(Observation observed, double duration, Revision execution,
                          Optional<Revision> boundary, NativeInputs.Request input) {
        public Attempt {
            Objects.requireNonNull(observed);
            Objects.requireNonNull(execution);
            Objects.requireNonNull(boundary);
            Objects.requireNonNull(input);
        }
    }
    public record Next(Observation observed, double duration, Optional<Revision> boundary,
                       NativeInputs.Request input, Optional<NativeRegistry> registry) {
        public Next(Observation observed, double duration, Optional<Revision> boundary,
                    NativeInputs.Request input) {
            this(observed, duration, boundary, input, Optional.empty());
        }
        public Next {
            Objects.requireNonNull(observed);
            Objects.requireNonNull(boundary);
            Objects.requireNonNull(input);
            Objects.requireNonNull(registry);
        }
        /** Borrow this actual registry for this attempt only. The retained registry is unchanged. */
        public Next usingRegistry(NativeRegistry value) {
            return new Next(observed, duration, boundary, input,
                            Optional.of(Objects.requireNonNull(value)));
        }
    }
    /** Present only after the native terminal returned. Native preparation excludes preference. */
    public record Preparation(MovementStatus detail, MovementRefusal refusal,
                              Optional<NativeRegistry.Preference> preference, long work,
                              long peakBytes, Optional<Vec3> avoidedVelocity) {}
    public record
        Report(Status status, boolean committed, Optional<Preparation> preparation,
               Optional<NativeRegistry.Detail> inputIssue, OptionalLong branch, long work,
               long totalWork, long residentBytes, long peakBytes, long conversionPeakBytes,
               long handleBytes, Optional<MovementStatus> resource, Optional<Throwable> failure) {}
    public record Build(Report report, Optional<NativeSteeringExecution> execution) {}
    public record Continued(Report report, NativeExecution.Result outcome) {}
    public record
        Resources(long work, long residentBytes, long peakBytes, Optional<MovementStatus> refusal) {
    }

    private NativeSteeringExecution(long handle) { super(handle); }
    public static Build create(NativeProfile profile, NativeRegistry registry, MovementModel model,
                               MovementWorld world, Attempt attempt, Limits limits,
                               NativeInputs.Limits inputs) {
        return createValue(Objects.requireNonNull(profile), Objects.requireNonNull(registry),
                           Objects.requireNonNull(model), Objects.requireNonNull(world),
                           Objects.requireNonNull(attempt), Objects.requireNonNull(limits),
                           Objects.requireNonNull(inputs));
    }
    public static Build create(NativeProfile profile, NativeRegistry registry, MovementModel model,
                               MovementWorld world, Attempt attempt, Limits limits,
                               NativeInputs.Limits inputs, NativeAvoidance.Independent avoidance) {
        return createAvoidingValue(Objects.requireNonNull(profile),
                                   Objects.requireNonNull(registry), Objects.requireNonNull(model),
                                   Objects.requireNonNull(world), Objects.requireNonNull(attempt),
                                   Objects.requireNonNull(limits), Objects.requireNonNull(inputs),
                                   Objects.requireNonNull(avoidance));
    }
    public static Build create(NativeProfile profile, NativeRegistry registry, MovementModel model,
                               MovementWorld world, Attempt attempt, Limits limits,
                               NativeInputs.Limits inputs, NativeAvoidance.Coordinated avoidance) {
        return createCoordinatedValue(
            Objects.requireNonNull(profile), Objects.requireNonNull(registry),
            Objects.requireNonNull(model), Objects.requireNonNull(world),
            Objects.requireNonNull(attempt), Objects.requireNonNull(limits),
            Objects.requireNonNull(inputs), Objects.requireNonNull(avoidance));
    }
    /** Explicit local-control values; owns the same physical slot/grant as profile calls. */
    public static Build createLocal(SteeringConfiguration configuration, NativeRegistry registry,
                                    MovementModel model, MovementWorld world, Attempt attempt,
                                    Limits limits, NativeInputs.Limits inputs) {
        return createStandalone(configuration, registry, model, world, attempt, limits, inputs,
                                null, false);
    }
    public static Build createLocal(SteeringConfiguration configuration, NativeRegistry registry,
                                    MovementModel model, MovementWorld world, Attempt attempt,
                                    Limits limits, NativeInputs.Limits inputs,
                                    NativeAvoidance.Independent avoidance) {
        return createStandalone(configuration, registry, model, world, attempt, limits, inputs,
                                Objects.requireNonNull(avoidance), false);
    }
    public static Build createLocal(SteeringConfiguration configuration, NativeRegistry registry,
                                    MovementModel model, MovementWorld world, Attempt attempt,
                                    Limits limits, NativeInputs.Limits inputs,
                                    NativeAvoidance.Coordinated avoidance) {
        return createStandalone(configuration, registry, model, world, attempt, limits, inputs,
                                Objects.requireNonNull(avoidance), true);
    }
    private static Build createStandalone(SteeringConfiguration configuration,
                                          NativeRegistry registry, MovementModel model,
                                          MovementWorld world, Attempt attempt, Limits limits,
                                          NativeInputs.Limits inputs, Object avoidance,
                                          boolean coordinated) {
        return createStandaloneValue(
            Objects.requireNonNull(configuration), Objects.requireNonNull(registry),
            Objects.requireNonNull(model), Objects.requireNonNull(world),
            Objects.requireNonNull(attempt), Objects.requireNonNull(limits),
            Objects.requireNonNull(inputs), avoidance, coordinated);
    }
    public Continued continueWith(MovementModel model, Next next, NativeInputs.Limits inputs,
                                  NativeAvoidance.Coordinated avoidance) {
        Objects.requireNonNull(model);
        Objects.requireNonNull(next);
        Objects.requireNonNull(inputs);
        Objects.requireNonNull(avoidance);
        long handle = enter();
        try {
            return continueCoordinatedValue(handle, model, next, inputs, avoidance);
        } finally {
            leave();
        }
    }
    /** Same grant, immutable configuration and actual authority. A committed transition stays pending. */
    public Continued continueWith(MovementModel model, Next next, NativeInputs.Limits inputs) {
        Objects.requireNonNull(model);
        Objects.requireNonNull(next);
        Objects.requireNonNull(inputs);
        long handle = enter();
        try {
            return continueValue(handle, model, next, inputs);
        } finally {
            leave();
        }
    }
    public Continued continueWith(MovementModel model, Next next, NativeInputs.Limits inputs,
                                  NativeAvoidance.Independent avoidance) {
        Objects.requireNonNull(model);
        Objects.requireNonNull(next);
        Objects.requireNonNull(inputs);
        Objects.requireNonNull(avoidance);
        long handle = enter();
        try {
            return continueAvoidingValue(handle, model, next, inputs, avoidance);
        } finally {
            leave();
        }
    }
    public Optional<Observation> frontier() {
        long handle = enter();
        try {
            return frontierValue(handle);
        } finally {
            leave();
        }
    }
    public Resources resources() {
        long handle = enter();
        try {
            return resourcesValue(handle);
        } finally {
            leave();
        }
    }
    @Override
    public NativeExecution.Result execution() {
        long handle = enter();
        try {
            return executionValue(handle);
        } finally {
            leave();
        }
    }
    @Override
    public NativeExecution.Result propose(Observation observed, double step) {
        Objects.requireNonNull(observed);
        long handle = enter();
        try {
            return proposeValue(handle, observed, step);
        } finally {
            leave();
        }
    }
    @Override
    public NativeExecution.Result acknowledge(NativeExecution.Receipt receipt) {
        Objects.requireNonNull(receipt);
        long handle = enter();
        try {
            return acknowledgeValue(handle, receipt);
        } finally {
            leave();
        }
    }
    @Override
    public NativeExecution.Result requestInterruption() {
        long handle = enter();
        try {
            return interruptValue(handle);
        } finally {
            leave();
        }
    }
    @Override
    public NativeExecution.Result pending() {
        long handle = enter();
        try {
            return pendingValue(handle);
        } finally {
            leave();
        }
    }
    @Override
    public NativeExecution.Samples samplePending(long sequence, Revision source,
                                                 NativeExecution.SamplingLimits limits) {
        Objects.requireNonNull(source);
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return samplePendingValue(handle, sequence, source, limits);
        } finally {
            leave();
        }
    }
    @Override
    public NativeEngagement.Build engagement(long maximumHandleBytes) {
        if (maximumHandleBytes < 0)
            throw new IllegalArgumentException("Negative engagement cap");
        long handle = enter();
        try {
            return engagementValue(handle, maximumHandleBytes);
        } finally {
            leave();
        }
    }
    @Override
    public NativeStop.Build stopped(long maximumHandleBytes) {
        if (maximumHandleBytes < 0)
            throw new IllegalArgumentException("Negative stop cap");
        long handle = enter();
        try {
            return stoppedValue(handle, maximumHandleBytes);
        } finally {
            leave();
        }
    }
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    private static native Build createStandaloneValue(SteeringConfiguration configuration,
                                                      NativeRegistry registry, MovementModel model,
                                                      MovementWorld world, Attempt attempt,
                                                      Limits limits, NativeInputs.Limits inputs,
                                                      Object avoidance, boolean coordinated);
    private static native Build createValue(NativeProfile profile, NativeRegistry registry,
                                            MovementModel model, MovementWorld world,
                                            Attempt attempt, Limits limits,
                                            NativeInputs.Limits inputs);
    private static native Continued continueValue(long handle, MovementModel model, Next next,
                                                  NativeInputs.Limits inputs);
    private static native Build createAvoidingValue(NativeProfile profile, NativeRegistry registry,
                                                    MovementModel model, MovementWorld world,
                                                    Attempt attempt, Limits limits,
                                                    NativeInputs.Limits inputs,
                                                    NativeAvoidance.Independent avoidance);
    private static native Continued continueAvoidingValue(long handle, MovementModel model,
                                                          Next next, NativeInputs.Limits inputs,
                                                          NativeAvoidance.Independent avoidance);
    private static native Build createCoordinatedValue(NativeProfile profile,
                                                       NativeRegistry registry, MovementModel model,
                                                       MovementWorld world, Attempt attempt,
                                                       Limits limits, NativeInputs.Limits inputs,
                                                       NativeAvoidance.Coordinated avoidance);
    private static native Continued continueCoordinatedValue(long handle, MovementModel model,
                                                             Next next, NativeInputs.Limits inputs,
                                                             NativeAvoidance.Coordinated avoidance);
    private static native Optional<Observation> frontierValue(long handle);
    private static native Resources resourcesValue(long handle);
    private static native NativeExecution.Result executionValue(long handle);
    private static native NativeExecution.Result proposeValue(long handle, Observation observed,
                                                              double step);
    private static native NativeExecution.Result acknowledgeValue(long handle,
                                                                  NativeExecution.Receipt receipt);
    private static native NativeExecution.Result interruptValue(long handle);
    private static native NativeExecution.Result pendingValue(long handle);
    private static native NativeExecution.Samples
    samplePendingValue(long handle, long sequence, Revision source,
                       NativeExecution.SamplingLimits limits);
    private static native NativeEngagement.Build engagementValue(long handle,
                                                                 long maximumHandleBytes);
    private static native NativeStop.Build stoppedValue(long handle, long maximumHandleBytes);
    private static native void destroyValue(long handle);
}

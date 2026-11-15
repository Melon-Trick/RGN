// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.steering;

import java.util.Objects;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.steering.NativeInputs;
import rgn.internal.jni.motion.steering.NativeRegistry;
import rgn.internal.jni.motion.avoidance.NativeAvoidance;
import rgn.internal.jni.navigation.execution.NativeExecution;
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
                          Optional<Revision> boundary, NativeInputs.Request input, long body) {
        public Attempt(Observation observed, double duration, Revision execution,
                       Optional<Revision> boundary, NativeInputs.Request input) {
            this(observed, duration, execution, boundary, input, observed.body());
        }
        public Attempt {
            Objects.requireNonNull(observed);
            Objects.requireNonNull(execution);
            Objects.requireNonNull(boundary);
            Objects.requireNonNull(input);
        }
    }
    public record Next(Observation observed, double duration, Optional<Revision> boundary,
                       NativeInputs.Request input, Optional<NativeRegistry> registry,
                       boolean integratedRegistry) {
        public Next(Observation observed, double duration, Optional<Revision> boundary,
                    NativeInputs.Request input, Optional<NativeRegistry> registry) {
            this(observed, duration, boundary, input, registry, false);
        }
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
    public record Report(Status status, boolean committed, Optional<Preparation> preparation,
                         Optional<NativeRegistry.Detail> inputIssue, OptionalLong branch, long work,
                         long totalWork, long residentBytes, long peakBytes,
                         long conversionPeakBytes, long inputBytes, long handleBytes,
                         Optional<MovementStatus> resource, Optional<Throwable> failure) {}
    public record Build(Report report, Optional<NativeSteeringExecution> execution) {}
    public record Continued(Report report, NativeExecution.Result outcome) {}
    public record Resources(long work, long residentBytes, long peakBytes,
                            Optional<MovementStatus> refusal, long remainingWork) {}

    private NativeSteeringExecution(long handle) { super(handle); }
    public static long controlBytes() { return controlBytesValue(); }
    public static Optional<Limits> profileLimits(NativeProfile profile, long work,
                                                 long conversionBytes) {
        if (work < 0 || conversionBytes < 0)
            throw new IllegalArgumentException("Negative phase limits");
        return profileLimitsValue(Objects.requireNonNull(profile), work, conversionBytes);
    }
    public static Build createLocal(SteeringConfiguration configuration, NativeRegistry registry,
                                    NativeInputs.Model model, MovementWorld world, Attempt attempt,
                                    Limits limits, NativeInputs.Limits inputs) {
        return createStandalone(configuration, registry, model, world, attempt, limits, inputs,
                                null, false);
    }
    public static Build create(NativeProfile profile, NativeRegistry registry,
                               NativeInputs.Model model, MovementWorld world, Attempt attempt,
                               Limits limits, NativeInputs.Limits inputs,
                               NativeAvoidance.Independent avoidance) {
        return createAvoidingValue(Objects.requireNonNull(profile), registry,
                                   Objects.requireNonNull(model), Objects.requireNonNull(world),
                                   Objects.requireNonNull(attempt), Objects.requireNonNull(limits),
                                   Objects.requireNonNull(inputs), avoidance);
    }
    public Continued continueWith(NativeInputs.Model model, Next next, NativeInputs.Limits inputs,
                                  NativeAvoidance.Independent avoidance) {
        Objects.requireNonNull(model);
        Objects.requireNonNull(next);
        Objects.requireNonNull(inputs);
        long handle = enter();
        try {
            return continueAvoidingValue(handle, model, next, inputs, avoidance);
        } finally {
            leave();
        }
    }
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
                                          NativeRegistry registry, Object model,
                                          MovementWorld world, Attempt attempt, Limits limits,
                                          NativeInputs.Limits inputs, Object avoidance,
                                          boolean coordinated) {
        return createStandaloneValue(
            Objects.requireNonNull(configuration), registry, Objects.requireNonNull(model),
            Objects.requireNonNull(world), Objects.requireNonNull(attempt),
            Objects.requireNonNull(limits), Objects.requireNonNull(inputs), avoidance, coordinated);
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
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    private static native Build createStandaloneValue(SteeringConfiguration configuration,
                                                      NativeRegistry registry, Object model,
                                                      MovementWorld world, Attempt attempt,
                                                      Limits limits, NativeInputs.Limits inputs,
                                                      Object avoidance, boolean coordinated);
    private static native Build createValue(NativeProfile profile, NativeRegistry registry,
                                            Object model, MovementWorld world, Attempt attempt,
                                            Limits limits, NativeInputs.Limits inputs);
    private static native Continued continueValue(long handle, Object model, Next next,
                                                  NativeInputs.Limits inputs);
    private static native Build createAvoidingValue(NativeProfile profile, NativeRegistry registry,
                                                    Object model, MovementWorld world,
                                                    Attempt attempt, Limits limits,
                                                    NativeInputs.Limits inputs,
                                                    NativeAvoidance.Independent avoidance);
    private static native Continued continueAvoidingValue(long handle, Object model, Next next,
                                                          NativeInputs.Limits inputs,
                                                          NativeAvoidance.Independent avoidance);
    private static native Build createCoordinatedValue(NativeProfile profile,
                                                       NativeRegistry registry, Object model,
                                                       MovementWorld world, Attempt attempt,
                                                       Limits limits, NativeInputs.Limits inputs,
                                                       NativeAvoidance.Coordinated avoidance);
    private static native Continued continueCoordinatedValue(long handle, Object model, Next next,
                                                             NativeInputs.Limits inputs,
                                                             NativeAvoidance.Coordinated avoidance);
    private static native Optional<Observation> frontierValue(long handle);
    private static native Resources resourcesValue(long handle);
    private static native void destroyValue(long handle);
    private static native long controlBytesValue();
    private static native Optional<Limits> profileLimitsValue(NativeProfile profile, long work,
                                                              long conversionBytes);
}

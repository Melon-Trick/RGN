// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.steering;

import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.motion.steering.BoundRecipe;
import rgn.motion.steering.Steering.ExtendedComposition;
import rgn.motion.steering.Steering.ExtendedReport;
import rgn.motion.steering.Steering.Input;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.Steering.SpringSettings;
import rgn.motion.steering.SteeringPhase;
import rgn.support.Status;

/**
 * Owned native axis recipe, closed explicitly on its creating thread.
 * Physical operations require an RGN-built recipe; implementing this interface does not
 * manufacture a native capability. Observations and admission remain per use.
 */
// clang-format off: Java non-sealed is one contextual keyword, not arithmetic.
public non-sealed interface SteeringRecipe extends SteeringChoice {
    // clang-format on
    /** Native payload and Java wire have independent caps; fixed owner/control sizes are reported. */
    public record
        Limits(long maximumKeyBytes, long maximumBytes, long maximumWireBytes, long work) {
        public Limits {
            if (maximumKeyBytes < 0 || maximumKeyBytes > Integer.MAX_VALUE || maximumBytes < 0 ||
                maximumWireBytes < 0 || work < 0)
                throw new IllegalArgumentException("Invalid steering recipe limits");
        }
    }
    public record Axes(Optional<String> radial, Optional<String> tangential,
                       Optional<String> linear, Optional<String> normal, Optional<String> facing,
                       Optional<String> drive, boolean normalVelocity) {}
    public record Report(Status status, Issue issue, long work, long keyBytes, long residentBytes,
                         long peakBytes, long quotaControlBytes, long handleBytes, long wireBytes) {
    }
    public record Build(Report report, Optional<SteeringRecipe> recipe) {}

    static Builder builder(Limits limits) { return new Builder(Objects.requireNonNull(limits)); }

    /** Owned snapshot, readable after close; contains no borrowed native pointer. */
    Axes axes();
    Report report();
    ExtendedReport compose(Input input, ExtendedComposition observations);
    /** Null keys inherit; all observation, epoch and admission checks remain native. */
    ExtendedReport compose(Input input, ExtendedComposition observations, SpringSettings spring);
    SteeringPhase.Preparation preparePhase(SteeringPhase.Request request, SteeringPhase.Host host);
    SteeringPhase.Preparation preparePhase(SteeringPhase.Request request, SteeringPhase.Host host,
                                           SteeringPhase.Boundary boundary);
    @Override void close();

    /** Setup values only: all axis validation, quota ownership and publication run in C++. */
    public static final class Builder {
        private final Limits limits;
        private final Thread owner = Thread.currentThread();
        private String radial, tangential, linear, normal, facing, drive;
        private boolean normalVelocity, sealed;
        private Builder(Limits limits) { this.limits = limits; }
        private void requireSetup() {
            if (Thread.currentThread() != owner || sealed)
                throw new IllegalStateException(
                    "Steering recipe builder is closed or on another thread");
        }
        public Builder radial(String key) {
            requireSetup();
            radial = Objects.requireNonNull(key);
            return this;
        }
        public Builder tangential(String key) {
            requireSetup();
            tangential = Objects.requireNonNull(key);
            return this;
        }
        public Builder linear(String key) {
            requireSetup();
            linear = Objects.requireNonNull(key);
            return this;
        }
        public Builder normal(String key) {
            requireSetup();
            normal = Objects.requireNonNull(key);
            return this;
        }
        public Builder facing(String key) {
            requireSetup();
            facing = Objects.requireNonNull(key);
            return this;
        }
        public Builder drive(String key) {
            requireSetup();
            drive = Objects.requireNonNull(key);
            return this;
        }
        public Builder normalVelocity() {
            requireSetup();
            normalVelocity = true;
            return this;
        }

        private Axes axes() {
            return new Axes(Optional.ofNullable(radial), Optional.ofNullable(tangential),
                            Optional.ofNullable(linear), Optional.ofNullable(normal),
                            Optional.ofNullable(facing), Optional.ofNullable(drive),
                            normalVelocity);
        }

        public Build build() {
            requireSetup();
            sealed = true;
            return BoundRecipe.create(limits, axes(), null);
        }

        /** Validates custom keys with this registry; the recipe retains data only. */
        public Build build(SteeringRegistry registry) {
            requireSetup();
            Objects.requireNonNull(registry);
            sealed = true;
            return BoundRecipe.create(limits, axes(), registry);
        }
    }
}

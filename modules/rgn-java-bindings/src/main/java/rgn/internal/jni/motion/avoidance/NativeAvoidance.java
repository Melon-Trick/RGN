// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.avoidance;
import java.util.Objects;
import java.util.Optional;
import rgn.geometry.Vec3;

/** Data borrowed for one actual native phase attempt. No Java avoidance calculation. */
public final class NativeAvoidance {
    private NativeAvoidance() {}
    public record VelocityPlane(Vec3 normal, double offset, double maximumResidual) {
        public VelocityPlane { Objects.requireNonNull(normal); }
    }
    /** Explicitly independent peers: no engagement, contingency or coordinated permit implied. */
    public record Independent(NativePopulation population, long selfIndex,
                              boolean selfHullCoversPhase, Optional<VelocityPlane> velocityPlane) {
        public Independent {
            Objects.requireNonNull(population);
            Objects.requireNonNull(velocityPlane);
            if (selfIndex < 0)
                throw new IllegalArgumentException("Negative self index");
        }
    }
}

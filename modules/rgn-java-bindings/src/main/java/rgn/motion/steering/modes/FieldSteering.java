// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.steering.modes;

import java.util.Optional;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.steering.BoundFieldSteering;
import rgn.motion.steering.Steering.Drive;
import rgn.motion.steering.Steering.PlaneCorrection;
import rgn.motion.steering.SteeringTargets.FixedLimits;
import rgn.motion.steering.SteeringTargets.Outcome;
import rgn.motion.steering.modes.SideSteering.GuideEpoch;
import rgn.movement.Observation;
import rgn.support.Revision;

/** Local preferences from host-supplied samples, bound to an exact body and field epoch. */
public final class FieldSteering {
    public record Observed(Observation body, GuideEpoch epoch) {}

    /** Missing coverage differs from a literal zero velocity. */
    public record VectorSample(Observed observed, Optional<Vec3> velocity) {}

    public record SurfaceSample(Observed observed, long support, Vec3 normal) {}

    public record Plane(Vec3 point, Vec3 normal) {}

    public record SurfaceReference(Observed observed, Optional<Plane> plane) {}

    public record TerrainSettings(Vec3 elevationAxis, double clearance, double minimumAlignment) {}

    /** The host authorizes this movement revision on the observed support. */
    public record ClimbSupport(SurfaceSample surface, Optional<Revision> movement) {}

    private FieldSteering() {}

    public static Outcome<Drive> vector(VectorSample sample, Observed current, FixedLimits limits) {
        return BoundFieldSteering.vector(sample, current, limits.work(), limits.maximumWireBytes());
    }

    public static Outcome<Drive> surfaceFlow(VectorSample sample, SurfaceSample surface,
                                             Observed current, FixedLimits limits) {
        return BoundFieldSteering.surfaceFlow(sample, surface, current, limits.work(),
                                              limits.maximumWireBytes());
    }

    public static Outcome<PlaneCorrection> surface(SurfaceReference sample, Observed current,
                                                   double signedDistance, FixedLimits limits) {
        return BoundFieldSteering.surface(sample, current, signedDistance, limits.work(),
                                          limits.maximumWireBytes());
    }

    public static Outcome<PlaneCorrection> terrain(SurfaceReference sample, Observed current,
                                                   TerrainSettings settings, FixedLimits limits) {
        return BoundFieldSteering.terrain(sample, current, settings, limits.work(),
                                          limits.maximumWireBytes());
    }

    /** Use the same authorized movement for admission of the proposed tangent velocity. */
    public static Outcome<Drive> climb(VectorSample sample, ClimbSupport support, Observed current,
                                       Revision movement, FixedLimits limits) {
        return BoundFieldSteering.climb(sample, support, current, movement, limits.work(),
                                        limits.maximumWireBytes());
    }
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.avoidance;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.geometry.Vec3;
import rgn.internal.jni.support.NativeOwner;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.support.Status;

/** Real prepared AvoidancePopulation, sharing its source and its source's PMR lifetime. */
public final class NativePopulation extends NativeOwner implements AvoidanceSnapshot {
    /** Checks the representation before a facade delegates to its borrowing operation. */
    public static NativePopulation requireBuilt(AvoidanceSnapshot value) {
        if (!(value instanceof NativePopulation population))
            throw new IllegalArgumentException("An RGN-built avoidance snapshot is required");
        return population;
    }

    public static NativePopulation nativeValue(AvoidanceSnapshot value) {
        if (!(Objects.requireNonNull(value) instanceof NativePopulation peer))
            throw new IllegalArgumentException("An RGN JNI avoidance population is required");
        peer.checkOpen();
        return peer;
    }
    public record Settings(double horizon, double maximumActorSpeed, double maximumActorRadius,
                           double clearance, Vec3 sideAxis, double perpendicularTolerance,
                           double normalInset, double maximumViolation) {
        public Settings { Objects.requireNonNull(sideAxis); }
    }
    public record Report(Status status, NativeNeighbors.Detail detail, long work,
                         long totalSetupWork, long handleBytes) {}
    public record Build(Report report, Optional<NativePopulation> population) {}
    public record Info(NativeNeighbors.Description description, Settings settings,
                       NativeNeighbors.Statistics statistics) {}
    private NativePopulation(long handle) { super(handle); }
    public static AvoidanceSnapshot.Build
    build(Metadata metadata, List<Actor> actors, Separation separation, Projection projection,
          Limits limits) {
        return buildValue(Objects.requireNonNull(metadata), Objects.requireNonNull(actors),
                          Objects.requireNonNull(separation), Objects.requireNonNull(projection),
                          Objects.requireNonNull(limits));
    }
    public Build share(long maximumHandleBytes) {
        if (maximumHandleBytes < 0)
            throw new IllegalArgumentException("Negative population handle limit");
        long handle = enter();
        try {
            return shareValue(handle, maximumHandleBytes);
        } finally {
            leave();
        }
    }
    public Info inspect() {
        long handle = enter();
        try {
            return inspectValue(handle);
        } finally {
            leave();
        }
    }
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    private static native Build shareValue(long handle, long maximumHandleBytes);
    private static native AvoidanceSnapshot.Build
    buildValue(Metadata metadata, List<Actor> actors, Separation separation, Projection projection,
               Limits limits);
    private static native Info inspectValue(long handle);
    private static native void destroyValue(long handle);
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.avoidance;

import java.util.List;
import java.util.Optional;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.movement.Observation;
import rgn.support.Revision;
import rgn.support.Status;

/**
 * Immutable observed population shared on its creating thread, closed explicitly.
 * Only an RGN-built instance represents a native snapshot capability.
 */
public interface AvoidanceSnapshot extends AutoCloseable {
    public record Actor(Observation observation, Bounds envelope, boolean hasVelocity) {}

    public record Metadata(Revision world, Revision population, Revision frame, Bounds coverage,
        double sampledAt, double validUntil) {}

    /** Outside actors stay within the declared displacement bound for the proof horizon. */
    public record Separation(
        double horizon, double maximumActorSpeed, double maximumActorRadius, double clearance) {}

    public record Projection(Vec3 sideAxis, double perpendicularTolerance, double normalInset,
        double maximumViolation) {}

    public record Limits(long work, long maximumBytes, long maximumActors, long maximumLeafActors,
        long maximumWireBytes) {
        public Limits {
            if (work < 0 || maximumBytes < 0 || maximumActors < 0 || maximumLeafActors < 0
                || maximumWireBytes < 0) {
                throw new IllegalArgumentException("Avoidance snapshot limits must be nonnegative");
            }
        }
    }

    public record Build(Status status, Optional<AvoidanceSnapshot> snapshot, long work,
        long residentBytes, long peakBytes) {}
    /** Work spent on this call and cumulatively on the shared source's setup grant. */
    public record PreparationReport(Status status, NeighborSnapshot.Detail detail, long work,
                                    long totalSetupWork, long handleBytes) {}
    public record Preparation(PreparationReport report, Optional<AvoidanceSnapshot> snapshot) {}
    /** Detached values for the existing neighbor source and this population's prepared settings. */
    public record
        Info(NeighborSnapshot.Info neighbors, Separation separation, Projection projection) {}

    /** Actor order supplies local indices; the input list is borrowed synchronously. */
    static Build build(Metadata snapshot, List<Actor> actors, Separation separation,
        Projection projection, Limits limits) {
        return NativePopulation.build(snapshot, actors, separation, projection, limits);
    }

    /** Opens a bounded read alias to this population's existing observation index. */
    default NeighborSnapshot.Build neighbors(long maximumHandleBytes) {
        return NativePopulation.requireBuilt(this).shareNeighbors(maximumHandleBytes);
    }

    /** Reads fixed metadata and current source counters on the owning thread, without spending setup work. */
    default Info inspect() { return NativePopulation.requireBuilt(this).inspect(); }

    /** Opens an independently closeable view with the same prepared settings and source.
     * The new handle has an explicit byte cap. The source keeps its cumulative setup grant. */
    default Preparation share(long maximumHandleBytes) {
        return NativePopulation.requireBuilt(this).share(maximumHandleBytes);
    }

    @Override void close();
}

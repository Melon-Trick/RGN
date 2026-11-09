// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.avoidance;

import java.util.List;
import java.util.Optional;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.transport.avoidance.NativeAvoidanceSnapshot;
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

    /** Actor order supplies local indices; the input list is borrowed synchronously. */
    static Build build(Metadata snapshot, List<Actor> actors, Separation separation,
        Projection projection, Limits limits) {
        return NativeAvoidanceSnapshot.build(snapshot, actors, separation, projection, limits);
    }

    @Override void close();
}

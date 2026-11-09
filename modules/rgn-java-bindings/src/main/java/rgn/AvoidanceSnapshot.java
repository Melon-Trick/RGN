// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;


import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Optional;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Vec3;
import rgn.GroupStart.Actor;
import rgn.GroupStart.Separation;
import rgn.GroupStart.Snapshot;
import rgn.internal.ffm.RgnAvoidanceSnapshotInput;
import rgn.internal.ffm.RgnAvoidanceSnapshotReport;
import rgn.internal.ffm.RgnGroupStartActor;
import rgn.internal.ffm.RgnNative;
import rgn.internal.transport.NativeStatus;

import static java.lang.foreign.ValueLayout.ADDRESS;

/** Immutable observed population shared by navigation owners on the calling thread. */
public final class AvoidanceSnapshot implements AutoCloseable {
    public record Projection(Vec3 sideAxis, double perpendicularTolerance, double normalInset,
                             double maximumViolation) {}

    public record Limits(long work, long maximumBytes, long maximumActors, long maximumLeafActors,
                         long maximumWireBytes) {
        public Limits {
            if (work < 0 || maximumBytes < 0 || maximumActors < 0
                || maximumLeafActors < 0 || maximumWireBytes < 0) {
                throw new IllegalArgumentException("Avoidance snapshot limits must be nonnegative");
            }
        }
    }

    public record Build(Status status, Optional<AvoidanceSnapshot> snapshot,
                        long work, long residentBytes, long peakBytes) {}

    private final Thread owner = Thread.currentThread();
    private MemorySegment handle;

    private AvoidanceSnapshot(MemorySegment handle) {
        this.handle = handle;
    }

    /** The actor order supplies snapshot-local indices. The input list is borrowed during this call. */
    public static Build build(Snapshot snapshot, List<Actor> actors, Separation separation,
                              Projection projection, Limits limits) {
        int count = actors.size();
        if (count == 0) {
            return rejected(Status.INVALID);
        }
        // A actors take O(A) wire bytes and conversion time. Charge the
        // fixed records too and let the native owner account for its index.
        long fixedBytes = RgnAvoidanceSnapshotInput.sizeof() + RgnAvoidanceSnapshotReport.sizeof() + ADDRESS.byteSize();
        if (count > limits.maximumActors() || fixedBytes > limits.maximumWireBytes()
            || count > (limits.maximumWireBytes() - fixedBytes) / RgnGroupStartActor.sizeof()) {
            return rejected(Status.MEMORY_LIMIT);
        }
        if (count > limits.work()) {
            return rejected(Status.WORK_LIMIT);
        }
        try (var call = Arena.ofConfined()) {
            var input = input(call, snapshot, separation, projection, limits);
            var report = RgnAvoidanceSnapshotReport.allocate(call);
            var result = call.allocate(ADDRESS);
            var status = NativeStatus.decode(RgnNative.rgnAvoidanceSnapshotBuild(input, GroupWire.actors(call, actors, count),
                count, result, report));
            var handle = result.get(ADDRESS, 0);
            try {
                return new Build(status,
                    status == Status.READY ? Optional.of(new AvoidanceSnapshot(handle)) : Optional.empty(),
                    RgnAvoidanceSnapshotReport.work(report), RgnAvoidanceSnapshotReport.residentBytes(report),
                    RgnAvoidanceSnapshotReport.peakBytes(report));
            } catch (RuntimeException | Error failure) {
                if (!handle.equals(MemorySegment.NULL)) {
                    RgnNative.rgnAvoidanceSnapshotDestroy(handle);
                }
                throw failure;
            }
        }
    }

    private static Build rejected(Status status) {
        return new Build(status, Optional.empty(), 0, 0, 0);
    }

    private static MemorySegment input(Arena call, Snapshot snapshot, Separation separation,
                                       Projection projection, Limits limits) {
        var input = RgnAvoidanceSnapshotInput.allocate(call);
        GroundWire.write(RgnAvoidanceSnapshotInput.world(input), snapshot.world());
        GroundWire.write(RgnAvoidanceSnapshotInput.population(input), snapshot.population());
        GroundWire.write(RgnAvoidanceSnapshotInput.frame(input), snapshot.frame());
        GroundWire.write(RgnAvoidanceSnapshotInput.coverage(input), snapshot.coverage());
        RgnAvoidanceSnapshotInput.sampledAt(input, snapshot.sampledAt());
        RgnAvoidanceSnapshotInput.validUntil(input, snapshot.validUntil());
        RgnAvoidanceSnapshotInput.horizon(input, separation.horizon());
        RgnAvoidanceSnapshotInput.maximumActorSpeed(input, separation.maximumActorSpeed());
        RgnAvoidanceSnapshotInput.maximumActorRadius(input, separation.maximumActorRadius());
        RgnAvoidanceSnapshotInput.clearance(input, separation.clearance());
        GroundWire.write(RgnAvoidanceSnapshotInput.sideAxis(input), projection.sideAxis());
        RgnAvoidanceSnapshotInput.perpendicularTolerance(input, projection.perpendicularTolerance());
        RgnAvoidanceSnapshotInput.normalInset(input, projection.normalInset());
        RgnAvoidanceSnapshotInput.maximumViolation(input, projection.maximumViolation());
        RgnAvoidanceSnapshotInput.work(input, limits.work());
        RgnAvoidanceSnapshotInput.maximumBytes(input, limits.maximumBytes());
        RgnAvoidanceSnapshotInput.maximumActors(input, limits.maximumActors());
        RgnAvoidanceSnapshotInput.maximumLeafActors(input, limits.maximumLeafActors());
        return input;
    }

    MemorySegment handle() {
        requireOwner();
        if (handle.equals(MemorySegment.NULL)) {
            throw new IllegalStateException("The avoidance snapshot is closed");
        }
        return handle;
    }

    private void requireOwner() {
        if (Thread.currentThread() != owner) {
            throw new IllegalStateException("The avoidance snapshot belongs to another thread");
        }
    }

    @Override
    public void close() {
        requireOwner();
        if (handle.equals(MemorySegment.NULL)) {
            return;
        }
        var status = NativeStatus.decode(RgnNative.rgnAvoidanceSnapshotDestroy(handle));
        if (status != Status.READY) {
            throw new IllegalStateException("Avoidance snapshot close failed: " + status);
        }
        handle = MemorySegment.NULL;
    }
}

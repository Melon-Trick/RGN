// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.function.Function;
import rgn.GroundPlanner.HostCallbacks;
import rgn.GroundPlanner.Status;
import rgn.GroupStart.Actor;
import rgn.GroupStart.Limits;
import rgn.GroupStart.Report;
import rgn.GroupStart.Separation;
import rgn.GroupStart.Snapshot;
import rgn.GroupStop.BoundsQuery;
import rgn.internal.ffm.RgnBounds;
import rgn.internal.ffm.RgnGroupStartActor;
import rgn.internal.ffm.RgnGroupStartInput;
import rgn.internal.ffm.RgnGroupStartReport;

final class GroupWire {
    private GroupWire() {}

    static Status preflight(int actorCount, int memberCount, int minimumMembers, long memberBytes, Limits limits) {
        if (memberCount < minimumMembers || actorCount < memberCount) {
            return Status.INVALID;
        }
        long bytes = RgnGroupStartActor.sizeof() * actorCount + memberBytes * memberCount;
        if (actorCount > limits.maximumActors() || memberCount > limits.maximumMembers()
            || bytes > limits.maximumBytes()) {
            return Status.MEMORY_LIMIT;
        }
        return Status.READY;
    }

    // O(A) time and wire bytes for A snapshot actors. Native index storage
    // is accounted separately by the bounded native proof.
    static MemorySegment actors(Arena call, List<Actor> actors, int actorCount) {
        var nativeActors = RgnGroupStartActor.allocateArray(actorCount, call);
        int index = 0;
        for (var actor : actors) {
            var output = RgnGroupStartActor.asSlice(nativeActors, index++);
            ExecutionWire.write(RgnGroupStartActor.observation(output), actor.observation());
            GroundWire.write(RgnGroupStartActor.envelope(output), actor.envelope());
            RgnGroupStartActor.hasVelocity(output, actor.hasVelocity() ? 1 : 0);
        }
        requireSize(index, actorCount);
        return nativeActors;
    }

    static Report report(Status status, MemorySegment result) {
        return new Report(status, RgnGroupStartReport.work(result), RgnGroupStartReport.peakBytes(result));
    }

    static final class BoundsCallback {
        private final Function<MemorySegment, BoundsQuery> query;
        private Throwable failure;

        BoundsCallback(Function<MemorySegment, BoundsQuery> query) {
            this.query = query;
        }

        int bounds(MemorySegment user, double begin, double end, MemorySegment bounds,
                   long available, MemorySegment work) {
            try {
                var result = query.apply(user).bounds(begin, end, available);
                if (result.status() == Status.READY) {
                    GroundWire.write(bounds.reinterpret(RgnBounds.sizeof()), result.bounds());
                }
                return HostCallbacks.outcome(result.status(), result.work(), available, work);
            } catch (Throwable error) {
                failure = error;
                return Status.CALLBACK_FAILURE.wire;
            }
        }

        void rethrow(String message) {
            if (failure != null) {
                throw new IllegalStateException(message, failure);
            }
        }
    }

    static void requireSize(int actual, int expected) {
        if (actual != expected) {
            throw new IllegalArgumentException("Group input lists changed during verification");
        }
    }

    static MemorySegment input(Arena call, Snapshot snapshot, Separation separation, Limits limits) {
        var output = RgnGroupStartInput.allocate(call);
        GroundWire.write(RgnGroupStartInput.world(output), snapshot.world());
        GroundWire.write(RgnGroupStartInput.population(output), snapshot.population());
        GroundWire.write(RgnGroupStartInput.frame(output), snapshot.frame());
        GroundWire.write(RgnGroupStartInput.coverage(output), snapshot.coverage());
        RgnGroupStartInput.sampledAt(output, snapshot.sampledAt());
        RgnGroupStartInput.validUntil(output, snapshot.validUntil());
        RgnGroupStartInput.horizon(output, separation.horizon());
        RgnGroupStartInput.maximumActorSpeed(output, separation.maximumActorSpeed());
        RgnGroupStartInput.maximumActorRadius(output, separation.maximumActorRadius());
        RgnGroupStartInput.clearance(output, separation.clearance());
        RgnGroupStartInput.work(output, limits.work());
        RgnGroupStartInput.maximumBytes(output, limits.maximumBytes());
        RgnGroupStartInput.maximumActors(output, limits.maximumActors());
        RgnGroupStartInput.maximumLeafActors(output, limits.maximumLeafActors());
        RgnGroupStartInput.maximumMembers(output, limits.maximumMembers());
        RgnGroupStartInput.maximumNeighbors(output, limits.maximumNeighbors());
        RgnGroupStartInput.maximumSubdivision(output, limits.maximumSubdivision());
        return output;
    }
}

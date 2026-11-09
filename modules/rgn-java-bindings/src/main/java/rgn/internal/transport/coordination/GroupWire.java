// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.coordination;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.function.Function;
import rgn.GroupStart.Actor;
import rgn.GroupStart.Limits;
import rgn.GroupStart.ProofEpoch;
import rgn.GroupStart.ProofLimits;
import rgn.GroupStart.Report;
import rgn.GroupStart.Separation;
import rgn.GroupStart.Snapshot;
import rgn.GroupStop.BoundsQuery;
import rgn.internal.ffm.RgnBounds;
import rgn.internal.ffm.RgnGroupProofInput;
import rgn.internal.ffm.RgnGroupStartActor;
import rgn.internal.ffm.RgnGroupStartInput;
import rgn.internal.ffm.RgnGroupStartReport;
import rgn.internal.transport.CallbackStatus;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.support.Status;

public final class GroupWire {
    private GroupWire() {}

    @FunctionalInterface
    public interface ProofCall {
        int verify(Arena call, MemorySegment members, MemorySegment report);
    }

    public static Status preflightProof(
        int memberCount, int minimumMembers, long memberBytes, ProofLimits limits) {
        if (memberCount < minimumMembers) {
            return Status.INVALID;
        }
        long fixed = RgnGroupProofInput.sizeof() + RgnGroupStartReport.sizeof();
        if (memberCount > limits.maximumMembers()
            || fixed + memberBytes * memberCount > limits.maximumBytes()) {
            return Status.MEMORY_LIMIT;
        }
        return Status.READY;
    }

    public static Status preflight(
        int actorCount, int memberCount, int minimumMembers, long memberBytes, Limits limits) {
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
    public static MemorySegment actors(Arena call, List<Actor> actors, int actorCount) {
        var nativeActors = RgnGroupStartActor.allocateArray(actorCount, call);
        int index = 0;
        for (var actor : actors) {
            var output = RgnGroupStartActor.asSlice(nativeActors, index++);
            MovementWire.write(RgnGroupStartActor.observation(output), actor.observation());
            GeometryWire.write(RgnGroupStartActor.envelope(output), actor.envelope());
            RgnGroupStartActor.hasVelocity(output, actor.hasVelocity() ? 1 : 0);
        }
        requireSize(index, actorCount);
        return nativeActors;
    }

    public static Report report(Status status, MemorySegment result) {
        return new Report(
            status, RgnGroupStartReport.work(result), RgnGroupStartReport.peakBytes(result));
    }

    public static final class BoundsCallback {
        private final Function<MemorySegment, BoundsQuery> query;
        private Throwable failure;

        public BoundsCallback(Function<MemorySegment, BoundsQuery> query) {
            this.query = query;
        }

        public int bounds(MemorySegment user, double begin, double end, MemorySegment bounds,
            long available, MemorySegment work) {
            try {
                var result = query.apply(user).bounds(begin, end, available);
                if (result.status() == Status.READY) {
                    GeometryWire.write(bounds.reinterpret(RgnBounds.sizeof()), result.bounds());
                }
                return CallbackStatus.outcome(result.status(), result.work(), available, work);
            } catch (Throwable error) {
                failure = error;
                return NativeStatus.encode(Status.CALLBACK_FAILURE);
            }
        }

        public void rethrow(String message) {
            if (failure != null) {
                throw new IllegalStateException(message, failure);
            }
        }
    }

    public static void requireSize(int actual, int expected) {
        if (actual != expected) {
            throw new IllegalArgumentException("Group input lists changed during verification");
        }
    }

    public static MemorySegment input(
        Arena call, Snapshot snapshot, Separation separation, Limits limits) {
        var output = RgnGroupStartInput.allocate(call);
        GeometryWire.write(RgnGroupStartInput.world(output), snapshot.world());
        GeometryWire.write(RgnGroupStartInput.population(output), snapshot.population());
        GeometryWire.write(RgnGroupStartInput.frame(output), snapshot.frame());
        GeometryWire.write(RgnGroupStartInput.coverage(output), snapshot.coverage());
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

    public static MemorySegment proofInput(Arena call, ProofEpoch epoch, ProofLimits limits) {
        var output = RgnGroupProofInput.allocate(call);
        GeometryWire.write(RgnGroupProofInput.world(output), epoch.world());
        GeometryWire.write(RgnGroupProofInput.population(output), epoch.population());
        GeometryWire.write(RgnGroupProofInput.frame(output), epoch.frame());
        RgnGroupProofInput.work(output, limits.work());
        RgnGroupProofInput.maximumBytes(output, limits.maximumBytes());
        RgnGroupProofInput.maximumMembers(output, limits.maximumMembers());
        RgnGroupProofInput.maximumNeighbors(output, limits.maximumNeighbors());
        RgnGroupProofInput.maximumSubdivision(output, limits.maximumSubdivision());
        return output;
    }
}

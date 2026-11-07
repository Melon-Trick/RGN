// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import rgn.GroundPlanner.HostCallbacks;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroupStart.Actor;
import rgn.GroupStart.Limits;
import rgn.GroupStart.Report;
import rgn.GroupStart.Separation;
import rgn.GroupStart.Snapshot;
import rgn.internal.ffm.RgnBounds;
import rgn.internal.ffm.RgnGroupStartReport;
import rgn.internal.ffm.RgnGroupStopBounds;
import rgn.internal.ffm.RgnGroupStopMember;
import rgn.internal.ffm.RgnNative;

import static java.lang.foreign.ValueLayout.JAVA_INT;

/** Verifies host braking traces from settled observations before requesting interruption. */
public final class GroupStop {
    private GroupStop() {}

    @FunctionalInterface
    public interface BoundsQuery {
        /** Enclose the reference point over the closed, phase-relative interval, including the hold. */
        BoundsResult bounds(double begin, double end, long availableWork);
    }

    public record BoundsResult(Status status, Bounds bounds, long work) {}

    public record Member(GroundExecution owner, Revision execution, long receiptSequence, int actorIndex,
                         double trackingError, State terminal, BoundsQuery trace) {}

    /** The host checks the exact stop commands and snapshot again when publishing the proved traces. */
    public static Report verify(Snapshot snapshot, List<Actor> actors, List<Member> members,
                                double duration, Separation separation, Limits limits) {
        int actorCount = actors.size();
        int memberCount = members.size();
        long bytesPerMember = RgnGroupStopMember.sizeof() + JAVA_INT.byteSize();
        var preflight = GroupWire.preflight(actorCount, memberCount, bytesPerMember, limits);
        if (preflight != Status.READY) {
            return new Report(preflight, 0, 0);
        }
        // G members use O(G) wire records and callback references but one
        // upcall stub. An arena slot selects the query in O(1). The native
        // callback and sweep work draw from the same proof grant.
        try (var call = Arena.ofConfined()) {
            var nativeActors = GroupWire.actors(call, actors, actorCount);
            var nativeMembers = RgnGroupStopMember.allocateArray(memberCount, call);
            var indices = call.allocate(JAVA_INT, memberCount);
            var queries = new ArrayList<BoundsQuery>(memberCount);
            var callbacks = new StopCallbacks(queries);
            var stub = RgnGroupStopBounds.allocate(callbacks::bounds, call);
            int index = 0;
            for (var member : members) {
                var output = RgnGroupStopMember.asSlice(nativeMembers, index);
                var slot = indices.asSlice(index * JAVA_INT.byteSize(), JAVA_INT.byteSize());
                slot.set(JAVA_INT, 0, index++);
                queries.add(member.trace());
                RgnGroupStopMember.plan(output, member.owner().groupProofHandle());
                GroundWire.write(RgnGroupStopMember.execution(output), member.execution());
                RgnGroupStopMember.receiptSequence(output, member.receiptSequence());
                RgnGroupStopMember.actorIndex(output, member.actorIndex());
                RgnGroupStopMember.trackingError(output, member.trackingError());
                GroundWire.write(RgnGroupStopMember.terminal(output), member.terminal());
                RgnGroupStopMember.bounds(output, stub);
                RgnGroupStopMember.user(output, slot);
            }
            GroupWire.requireSize(index, memberCount);
            var input = GroupWire.input(call, snapshot, separation, limits);
            var result = RgnGroupStartReport.allocate(call);
            var status = Status.fromWire(RgnNative.rgnVerifyGroupStop(input, nativeActors, actorCount,
                nativeMembers, memberCount, duration, result));
            if (callbacks.failure != null) {
                throw new IllegalStateException("RGN group stop bounds callback failed", callbacks.failure);
            }
            return GroupWire.report(status, result);
        }
    }

    private static final class StopCallbacks {
        private final List<BoundsQuery> queries;
        private Throwable failure;

        StopCallbacks(List<BoundsQuery> queries) {
            this.queries = queries;
        }

        int bounds(MemorySegment user, double begin, double end, MemorySegment bounds,
                   long available, MemorySegment work) {
            try {
                int index = user.reinterpret(JAVA_INT.byteSize()).get(JAVA_INT, 0);
                var result = queries.get(index).bounds(begin, end, available);
                if (result.status() == Status.READY) {
                    GroundWire.write(bounds.reinterpret(RgnBounds.sizeof()), result.bounds());
                }
                return HostCallbacks.outcome(result.status(), result.work(), available, work);
            } catch (Throwable error) {
                failure = error;
                return Status.CALLBACK_FAILURE.wire;
            }
        }
    }
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import rgn.GroundExecution.Observation;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Revision;
import rgn.internal.ffm.RgnGroupStartActor;
import rgn.internal.ffm.RgnGroupStartInput;
import rgn.internal.ffm.RgnGroupStartMember;
import rgn.internal.ffm.RgnGroupStartReport;
import rgn.internal.ffm.RgnNative;

/** Verifies a synchronous start against the native reference paths and a complete snapshot. */
public final class GroupStart {
    private GroupStart() {}

    public record Actor(Observation observation, Bounds envelope, boolean hasVelocity) {}

    /** Selects a pending begin and its actor index in the snapshot. */
    public record Member(GroundExecution owner, Revision execution, long sequence, int actorIndex,
                         double trackingError) {}

    public record Snapshot(Revision world, Revision population, Revision frame, Bounds coverage,
                           double sampledAt, double validUntil) {}

    /** Outside actors stay within the declared displacement bound for the proof horizon. */
    public record Separation(double horizon, double maximumActorSpeed, double maximumActorRadius,
                             double clearance) {}

    public record Limits(long work, long maximumBytes, long maximumActors, long maximumLeafActors,
                         long maximumMembers, long maximumNeighbors, int maximumSubdivision) {
        public Limits {
            if (work < 0 || maximumBytes < 0 || maximumActors < 0 || maximumLeafActors < 0
                || maximumMembers < 0 || maximumNeighbors < 0 || maximumSubdivision < 0) {
                throw new IllegalArgumentException("Group start limits must be nonnegative");
            }
        }
    }

    public record Report(Status status, long work, long peakBytes) {}

    /**
     * Members use strictly increasing actor indices. The lists are borrowed for this call.
     * After READY the host must atomically compare the observations and apply the exact proved
     * commands with the declared tracking error. Receipts still go to the individual authorities.
     */
    public static Report verify(Snapshot snapshot, List<Actor> actors, List<Member> members,
                                Separation separation, Limits limits) {
        int actorCount = actors.size();
        int memberCount = members.size();
        if (memberCount < 2 || actorCount < memberCount) {
            return new Report(Status.INVALID, 0, 0);
        }
        long bytes = RgnGroupStartActor.sizeof() * actorCount + RgnGroupStartMember.sizeof() * memberCount;
        if (actorCount > limits.maximumActors() || memberCount > limits.maximumMembers()
            || bytes > limits.maximumBytes()) {
            return new Report(Status.MEMORY_LIMIT, 0, 0);
        }
        // O(A + G) time and temporary wire bytes for A actors and G members.
        // The native snapshot index and sweep use the separately bounded native arena.
        try (var call = Arena.ofConfined()) {
            var nativeActors = RgnGroupStartActor.allocateArray(actorCount, call);
            int index = 0;
            for (var actor : actors) {
                var output = RgnGroupStartActor.asSlice(nativeActors, index++);
                ExecutionWire.write(RgnGroupStartActor.observation(output), actor.observation());
                GroundWire.write(RgnGroupStartActor.envelope(output), actor.envelope());
                RgnGroupStartActor.hasVelocity(output, actor.hasVelocity() ? 1 : 0);
            }
            requireSize(index, actorCount);
            var nativeMembers = RgnGroupStartMember.allocateArray(memberCount, call);
            index = 0;
            for (var member : members) {
                var output = RgnGroupStartMember.asSlice(nativeMembers, index++);
                RgnGroupStartMember.plan(output, member.owner().groupStartHandle());
                GroundWire.write(RgnGroupStartMember.execution(output), member.execution());
                RgnGroupStartMember.sequence(output, member.sequence());
                RgnGroupStartMember.actorIndex(output, member.actorIndex());
                RgnGroupStartMember.trackingError(output, member.trackingError());
            }
            requireSize(index, memberCount);
            var input = RgnGroupStartInput.allocate(call);
            writeInput(input, snapshot, separation, limits);
            var result = RgnGroupStartReport.allocate(call);
            var status = Status.fromWire(RgnNative.rgnVerifyGroupStart(input, nativeActors, actorCount,
                nativeMembers, memberCount, result));
            return new Report(status, RgnGroupStartReport.work(result), RgnGroupStartReport.peakBytes(result));
        }
    }

    private static void requireSize(int actual, int expected) {
        if (actual != expected) {
            throw new IllegalArgumentException("Group start input lists changed during verification");
        }
    }

    private static void writeInput(MemorySegment output, Snapshot snapshot, Separation separation, Limits limits) {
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
    }
}

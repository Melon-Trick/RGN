// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.util.List;
import rgn.geometry.Bounds;
import rgn.internal.ffm.RgnGroupStartMember;
import rgn.internal.ffm.RgnGroupStartReport;
import rgn.internal.ffm.RgnNative;
import rgn.internal.runtime.navigation.NativeExecution;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.avoidance.NativeAvoidanceSnapshot;
import rgn.internal.transport.coordination.GroupWire;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.movement.Observation;
import rgn.navigation.execution.MovementExecution;
import rgn.support.Revision;
import rgn.support.Status;

/** Verifies a synchronous start against the native reference paths and a complete snapshot. */
public final class GroupStart {
    private GroupStart() {}

    public record Actor(Observation observation, Bounds envelope, boolean hasVelocity) {}

    /** Selects a pending begin and its actor index in the snapshot. */
    public record Member(MovementExecution owner, Revision execution, long sequence, int actorIndex,
                         double trackingError) {}

    public record Snapshot(Revision world, Revision population, Revision frame, Bounds coverage,
                           double sampledAt, double validUntil) {}

    /** The current revisions under which the host will compare and apply the proved commands. */
    public record ProofEpoch(Revision world, Revision population, Revision frame) {}

    /** Per-attempt limits. Snapshot construction and resident storage have separate limits. */
    public record ProofLimits(long work, long maximumBytes, long maximumMembers, long maximumNeighbors,
                              int maximumSubdivision) {
        public ProofLimits {
            if (work < 0 || maximumBytes < 0 || maximumMembers < 0 || maximumNeighbors < 0
                || maximumSubdivision < 0) {
                throw new IllegalArgumentException("Group proof limits must be nonnegative");
            }
        }
    }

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
     * A local steering phase must release at its endpoint and use the snapshot frame.
     * After READY the host must atomically compare the observations and apply the exact proved
     * commands with the declared tracking error. Receipts still go to the individual authorities.
     */
    public static Report verify(Snapshot snapshot, List<Actor> actors, List<Member> members,
                                Separation separation, Limits limits) {
        int actorCount = actors.size();
        int memberCount = members.size();
        var preflight = GroupWire.preflight(actorCount, memberCount, 2, RgnGroupStartMember.sizeof(), limits);
        if (preflight != Status.READY) {
            return new Report(preflight, 0, 0);
        }
        // O(A + G) time and temporary wire bytes for A actors and G members.
        // The native snapshot index and sweep use the separately bounded native arena.
        return verifyMembers(members, memberCount, (call, nativeMembers, result) ->
            RgnNative.rgnVerifyGroupStart(GroupWire.input(call, snapshot, separation, limits),
                GroupWire.actors(call, actors, actorCount), actorCount, nativeMembers, memberCount, result));
    }

    /** Borrows the snapshot on its owner thread. Publication and receipts follow the same rules. */
    public static Report verify(AvoidanceSnapshot snapshot, ProofEpoch epoch, List<Member> members,
                                ProofLimits limits) {
        var handle = NativeAvoidanceSnapshot.handle(snapshot);
        int memberCount = members.size();
        var preflight = GroupWire.preflightProof(memberCount, 2, RgnGroupStartMember.sizeof(), limits);
        if (preflight != Status.READY) {
            return new Report(preflight, 0, 0);
        }
        // O(G) time and temporary wire bytes for members. The resident actor
        // index is borrowed in O(1) and charged to its owner.
        return verifyMembers(members, memberCount, (call, nativeMembers, result) ->
            RgnNative.rgnVerifyGroupStartWithSnapshot(GroupWire.proofInput(call, epoch, limits),
                handle, nativeMembers, memberCount, result));
    }

    private static Report verifyMembers(List<Member> members, int memberCount, GroupWire.ProofCall invoke) {
        try (var call = Arena.ofConfined()) {
            var nativeMembers = RgnGroupStartMember.allocateArray(memberCount, call);
            int index = 0;
            for (var member : members) {
                var output = RgnGroupStartMember.asSlice(nativeMembers, index++);
                RgnGroupStartMember.plan(output, NativeExecution.planHandle(member.owner()));
                GroundWire.write(RgnGroupStartMember.execution(output), member.execution());
                RgnGroupStartMember.sequence(output, member.sequence());
                RgnGroupStartMember.actorIndex(output, member.actorIndex());
                RgnGroupStartMember.trackingError(output, member.trackingError());
            }
            GroupWire.requireSize(index, memberCount);
            var result = RgnGroupStartReport.allocate(call);
            var status = NativeStatus.decode(invoke.verify(call, nativeMembers, result));
            return GroupWire.report(status, result);
        }
    }
}

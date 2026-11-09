// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.util.ArrayList;
import java.util.List;
import rgn.GroupStart.Actor;
import rgn.GroupStart.Limits;
import rgn.GroupStart.ProofEpoch;
import rgn.GroupStart.ProofLimits;
import rgn.GroupStart.Report;
import rgn.GroupStart.Separation;
import rgn.GroupStart.Snapshot;
import rgn.geometry.Bounds;
import rgn.internal.ffm.RgnGroupStartReport;
import rgn.internal.ffm.RgnGroupStopBounds;
import rgn.internal.ffm.RgnGroupStopMember;
import rgn.internal.ffm.RgnNative;
import rgn.internal.runtime.navigation.NativeExecution;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.avoidance.NativeAvoidanceSnapshot;
import rgn.internal.transport.coordination.GroupWire;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.movement.State;
import rgn.navigation.execution.MovementExecution;
import rgn.support.Revision;
import rgn.support.Status;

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

    public record Member(MovementExecution owner, Revision execution, long receiptSequence, int actorIndex,
                         double trackingError, State terminal, BoundsQuery trace) {}

    /** The host checks the exact stop commands and snapshot again when publishing the proved traces. */
    public static Report verify(Snapshot snapshot, List<Actor> actors, List<Member> members,
                                double duration, Separation separation, Limits limits) {
        int actorCount = actors.size();
        int memberCount = members.size();
        long bytesPerMember = RgnGroupStopMember.sizeof() + JAVA_INT.byteSize();
        var preflight = GroupWire.preflight(actorCount, memberCount, 2, bytesPerMember, limits);
        if (preflight != Status.READY) {
            return new Report(preflight, 0, 0);
        }
        return verifyMembers(members, memberCount, (call, nativeMembers, result) ->
            RgnNative.rgnVerifyGroupStop(GroupWire.input(call, snapshot, separation, limits),
                GroupWire.actors(call, actors, actorCount), actorCount, nativeMembers, memberCount, duration, result));
    }

    /** Borrows the snapshot on its owner thread. The host still validates and publishes the traces. */
    public static Report verify(AvoidanceSnapshot snapshot, ProofEpoch epoch, List<Member> members,
                                double duration, ProofLimits limits) {
        var handle = NativeAvoidanceSnapshot.handle(snapshot);
        int memberCount = members.size();
        long bytesPerMember = RgnGroupStopMember.sizeof() + JAVA_INT.byteSize();
        var preflight = GroupWire.preflightProof(memberCount, 2, bytesPerMember, limits);
        if (preflight != Status.READY) {
            return new Report(preflight, 0, 0);
        }
        return verifyMembers(members, memberCount, (call, nativeMembers, result) ->
            RgnNative.rgnVerifyGroupStopWithSnapshot(GroupWire.proofInput(call, epoch, limits),
                handle, nativeMembers, memberCount, duration, result));
    }

    private static Report verifyMembers(List<Member> members, int memberCount, GroupWire.ProofCall invoke) {
        // G members use O(G) wire records and callback references but one
        // upcall stub. An arena slot selects the query in O(1). The native
        // callback and sweep work draw from the same proof grant.
        try (var call = Arena.ofConfined()) {
            var nativeMembers = RgnGroupStopMember.allocateArray(memberCount, call);
            var indices = call.allocate(JAVA_INT, memberCount);
            var queries = new ArrayList<BoundsQuery>(memberCount);
            var callbacks = new GroupWire.BoundsCallback(user ->
                queries.get(user.reinterpret(JAVA_INT.byteSize()).get(JAVA_INT, 0)));
            var stub = RgnGroupStopBounds.allocate(callbacks::bounds, call);
            int index = 0;
            for (var member : members) {
                var output = RgnGroupStopMember.asSlice(nativeMembers, index);
                var slot = indices.asSlice(index * JAVA_INT.byteSize(), JAVA_INT.byteSize());
                slot.set(JAVA_INT, 0, index++);
                queries.add(member.trace());
                RgnGroupStopMember.plan(output, NativeExecution.planHandle(member.owner()));
                GroundWire.write(RgnGroupStopMember.execution(output), member.execution());
                RgnGroupStopMember.receiptSequence(output, member.receiptSequence());
                RgnGroupStopMember.actorIndex(output, member.actorIndex());
                RgnGroupStopMember.trackingError(output, member.trackingError());
                GroundWire.write(RgnGroupStopMember.terminal(output), member.terminal());
                RgnGroupStopMember.bounds(output, stub);
                RgnGroupStopMember.user(output, slot);
            }
            GroupWire.requireSize(index, memberCount);
            var result = RgnGroupStartReport.allocate(call);
            var status = NativeStatus.decode(invoke.verify(call, nativeMembers, result));
            callbacks.rethrow("RGN group stop bounds callback failed");
            return GroupWire.report(status, result);
        }
    }
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.coordination;

import java.lang.foreign.Arena;
import java.util.ArrayList;
import java.util.List;
import rgn.coordination.GroupStart;
import rgn.coordination.GroupStop;
import rgn.internal.ffm.RgnGroupStartMember;
import rgn.internal.ffm.RgnGroupStartReport;
import rgn.internal.ffm.RgnGroupStopBounds;
import rgn.internal.ffm.RgnGroupStopMember;
import rgn.internal.ffm.RgnNative;
import rgn.internal.runtime.navigation.NativeExecution;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.avoidance.NativeAvoidanceSnapshot;
import rgn.internal.transport.avoidance.SeparationWire;
import rgn.motion.avoidance.AvoidanceSnapshot.Actor;
import rgn.motion.avoidance.AvoidanceSnapshot.Metadata;
import rgn.motion.avoidance.AvoidanceSnapshot.Separation;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.avoidance.SeparationProof.BoundsQuery;
import rgn.motion.avoidance.SeparationProof.Limits;
import rgn.motion.avoidance.SeparationProof.ProofEpoch;
import rgn.motion.avoidance.SeparationProof.ProofLimits;
import rgn.motion.avoidance.SeparationProof.Report;
import rgn.support.Status;

import static java.lang.foreign.ValueLayout.JAVA_INT;

public final class GroupWire {
    private GroupWire() {}

    public static Report verifyStart(Metadata snapshot, List<Actor> actors,
        List<GroupStart.Member> members, Separation separation, Limits limits) {
        int actorCount = actors.size();
        int memberCount = members.size();
        var preflight = SeparationWire.preflight(
            actorCount, memberCount, 2, RgnGroupStartMember.sizeof(), limits);
        if (preflight != Status.READY) {
            return new Report(preflight, 0, 0);
        }
        // O(A + G) time and temporary wire bytes for A actors and G members.
        // The native snapshot index and sweep use the separately bounded native arena.
        return verifyStartMembers(members, memberCount,
            (call, nativeMembers, result)
                -> RgnNative.rgnVerifyGroupStart(
                    SeparationWire.input(call, snapshot, separation, limits),
                    SeparationWire.actors(call, actors, actorCount), actorCount, nativeMembers,
                    memberCount, result));
    }

    /** Borrows the snapshot on its owner thread. Publication and receipts follow the same rules. */
    public static Report verifyStart(AvoidanceSnapshot snapshot, ProofEpoch epoch,
        List<GroupStart.Member> members, ProofLimits limits) {
        var handle = NativeAvoidanceSnapshot.handle(snapshot);
        int memberCount = members.size();
        var preflight =
            SeparationWire.preflightProof(memberCount, 2, RgnGroupStartMember.sizeof(), limits);
        if (preflight != Status.READY) {
            return new Report(preflight, 0, 0);
        }
        // O(G) time and temporary wire bytes for members. The resident actor
        // index is borrowed in O(1) and charged to its owner.
        return verifyStartMembers(members, memberCount,
            (call, nativeMembers, result)
                -> RgnNative.rgnVerifyGroupStartWithSnapshot(
                    SeparationWire.proofInput(call, epoch, limits), handle, nativeMembers,
                    memberCount, result));
    }

    private static Report verifyStartMembers(
        List<GroupStart.Member> members, int memberCount, SeparationWire.ProofCall invoke) {
        try (var call = Arena.ofConfined()) {
            var nativeMembers = RgnGroupStartMember.allocateArray(memberCount, call);
            int index = 0;
            for (var member : members) {
                var output = RgnGroupStartMember.asSlice(nativeMembers, index++);
                RgnGroupStartMember.plan(output, NativeExecution.planHandle(member.owner()));
                GeometryWire.write(RgnGroupStartMember.execution(output), member.execution());
                RgnGroupStartMember.sequence(output, member.sequence());
                RgnGroupStartMember.actorIndex(output, member.actorIndex());
                RgnGroupStartMember.trackingError(output, member.trackingError());
            }
            SeparationWire.requireSize(index, memberCount);
            var result = RgnGroupStartReport.allocate(call);
            var status = NativeStatus.decode(invoke.verify(call, nativeMembers, result));
            return SeparationWire.report(status, result);
        }
    }
    public static Report verifyStop(Metadata snapshot, List<Actor> actors,
        List<GroupStop.Member> members, double duration, Separation separation, Limits limits) {
        int actorCount = actors.size();
        int memberCount = members.size();
        long bytesPerMember = RgnGroupStopMember.sizeof() + JAVA_INT.byteSize();
        var preflight =
            SeparationWire.preflight(actorCount, memberCount, 2, bytesPerMember, limits);
        if (preflight != Status.READY) {
            return new Report(preflight, 0, 0);
        }
        return verifyStopMembers(members, memberCount,
            (call, nativeMembers, result)
                -> RgnNative.rgnVerifyGroupStop(
                    SeparationWire.input(call, snapshot, separation, limits),
                    SeparationWire.actors(call, actors, actorCount), actorCount, nativeMembers,
                    memberCount, duration, result));
    }

    /** Borrows the snapshot on its owner thread. The host still validates and publishes the traces. */
    public static Report verifyStop(AvoidanceSnapshot snapshot, ProofEpoch epoch,
        List<GroupStop.Member> members, double duration, ProofLimits limits) {
        var handle = NativeAvoidanceSnapshot.handle(snapshot);
        int memberCount = members.size();
        long bytesPerMember = RgnGroupStopMember.sizeof() + JAVA_INT.byteSize();
        var preflight = SeparationWire.preflightProof(memberCount, 2, bytesPerMember, limits);
        if (preflight != Status.READY) {
            return new Report(preflight, 0, 0);
        }
        return verifyStopMembers(members, memberCount,
            (call, nativeMembers, result)
                -> RgnNative.rgnVerifyGroupStopWithSnapshot(
                    SeparationWire.proofInput(call, epoch, limits), handle, nativeMembers,
                    memberCount, duration, result));
    }

    private static Report verifyStopMembers(
        List<GroupStop.Member> members, int memberCount, SeparationWire.ProofCall invoke) {
        // G members use O(G) wire records and callback references but one
        // upcall stub. An arena slot selects the query in O(1). The native
        // callback and sweep work draw from the same proof grant.
        try (var call = Arena.ofConfined()) {
            var nativeMembers = RgnGroupStopMember.allocateArray(memberCount, call);
            var indices = call.allocate(JAVA_INT, memberCount);
            var queries = new ArrayList<BoundsQuery>(memberCount);
            var callbacks = new SeparationWire.BoundsCallback(
                user -> queries.get(user.reinterpret(JAVA_INT.byteSize()).get(JAVA_INT, 0)));
            var stub = RgnGroupStopBounds.allocate(callbacks::bounds, call);
            int index = 0;
            for (var member : members) {
                var output = RgnGroupStopMember.asSlice(nativeMembers, index);
                var slot = indices.asSlice(index * JAVA_INT.byteSize(), JAVA_INT.byteSize());
                slot.set(JAVA_INT, 0, index++);
                queries.add(member.trace());
                RgnGroupStopMember.plan(output, NativeExecution.planHandle(member.owner()));
                GeometryWire.write(RgnGroupStopMember.execution(output), member.execution());
                RgnGroupStopMember.receiptSequence(output, member.receiptSequence());
                RgnGroupStopMember.actorIndex(output, member.actorIndex());
                RgnGroupStopMember.trackingError(output, member.trackingError());
                GeometryWire.write(RgnGroupStopMember.terminal(output), member.terminal());
                RgnGroupStopMember.bounds(output, stub);
                RgnGroupStopMember.user(output, slot);
            }
            SeparationWire.requireSize(index, memberCount);
            var result = RgnGroupStartReport.allocate(call);
            var status = NativeStatus.decode(invoke.verify(call, nativeMembers, result));
            callbacks.rethrow("RGN group stop bounds callback failed");
            return SeparationWire.report(status, result);
        }
    }
}

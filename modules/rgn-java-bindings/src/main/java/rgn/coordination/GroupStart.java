// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.coordination;

import java.util.List;
import rgn.internal.jni.coordination.GroupProof;
import rgn.internal.jni.coordination.NativeGroupStart;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.internal.transport.coordination.GroupWire;
import rgn.motion.avoidance.AvoidanceSnapshot.Actor;
import rgn.motion.avoidance.AvoidanceSnapshot.Metadata;
import rgn.motion.avoidance.AvoidanceSnapshot.Separation;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.avoidance.SeparationProof.Limits;
import rgn.motion.avoidance.SeparationProof.ProofEpoch;
import rgn.motion.avoidance.SeparationProof.ProofLimits;
import rgn.motion.avoidance.SeparationProof.Report;
import rgn.navigation.execution.MovementExecution;
import rgn.support.Revision;

/** Verifies a synchronous start against the native reference paths and a complete snapshot. */
public final class GroupStart {
    private GroupStart() {}

    /** Selects a pending begin and its actor index in the snapshot. */
    public record Member(MovementExecution owner, Revision execution, long sequence, int actorIndex,
        double trackingError) {}

    /**
     * Members use strictly increasing actor indices. The lists are borrowed for this call.
     * A local steering phase must release at its endpoint and use the snapshot frame.
     * After READY the host must atomically compare the observations and apply the exact proved
     * commands with the declared tracking error. Receipts still go to the individual authorities.
     */
    public static Report verify(Metadata snapshot, List<Actor> actors, List<Member> members,
        Separation separation, Limits limits) {
        return GroupProof.verifyRaw(
            actors, members, limits, Member::owner,
            values
            -> NativeGroupStart.verify(snapshot, actors, values, separation, limits),
            values -> GroupWire.verifyStart(snapshot, actors, values, separation, limits));
    }

    /** Borrows the snapshot on its owner thread. Publication and receipts follow the same rules. */
    public static Report verify(
        AvoidanceSnapshot snapshot, ProofEpoch epoch, List<Member> members, ProofLimits limits) {
        if (snapshot instanceof NativePopulation population)
            return NativeGroupStart.verify(population, epoch, members, limits);
        return GroupWire.verifyStart(snapshot, epoch, members, limits);
    }
}

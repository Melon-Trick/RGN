// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.coordination;

import java.util.List;
import rgn.internal.jni.coordination.NativeGroupStop;
import rgn.motion.avoidance.AvoidanceSnapshot.Actor;
import rgn.motion.avoidance.AvoidanceSnapshot.Metadata;
import rgn.motion.avoidance.AvoidanceSnapshot.Separation;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.avoidance.SeparationProof.BoundsQuery;
import rgn.motion.avoidance.SeparationProof.Limits;
import rgn.motion.avoidance.SeparationProof.ProofEpoch;
import rgn.motion.avoidance.SeparationProof.ProofLimits;
import rgn.motion.avoidance.SeparationProof.Report;
import rgn.movement.State;
import rgn.navigation.execution.MovementExecution;
import rgn.support.Revision;

/** Verifies host braking traces from settled observations before requesting interruption. */
public final class GroupStop {
    private GroupStop() {}

    public record Member(MovementExecution owner, Revision execution, long receiptSequence,
        int actorIndex, double trackingError, State terminal, BoundsQuery trace) {}

    /** The host checks the exact stop commands and snapshot again when publishing the proved traces. */
    public static Report verify(Metadata snapshot, List<Actor> actors, List<Member> members,
                                double duration, Separation separation, Limits limits) {
        return NativeGroupStop.verify(snapshot, actors, members, duration, separation, limits);
    }

    /** Borrows the snapshot on its owner thread. The host still validates and publishes the traces. */
    public static Report verify(AvoidanceSnapshot snapshot, ProofEpoch epoch, List<Member> members,
                                double duration, ProofLimits limits) {
        return NativeGroupStop.verify(snapshot, epoch, members, duration, limits);
    }
}

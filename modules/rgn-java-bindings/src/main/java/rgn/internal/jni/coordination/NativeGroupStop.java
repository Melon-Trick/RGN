// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.coordination;

import java.util.List;
import java.util.Objects;
import rgn.coordination.GroupStop.Member;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.internal.jni.motion.avoidance.NativeProofResult;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.avoidance.AvoidanceSnapshot.Actor;
import rgn.motion.avoidance.AvoidanceSnapshot.Metadata;
import rgn.motion.avoidance.AvoidanceSnapshot.Separation;
import rgn.motion.avoidance.SeparationProof.Limits;
import rgn.motion.avoidance.SeparationProof.ProofEpoch;
import rgn.motion.avoidance.SeparationProof.ProofLimits;
import rgn.motion.avoidance.SeparationProof.Report;
import rgn.support.Status;

/** Synchronous adaptation of public values to the kernel's receipt-backed stop proof. */
public final class NativeGroupStop {
    private NativeGroupStop() {}
    public static Report verify(Metadata snapshot, List<Actor> actors, List<Member> members,
                                double duration, Separation separation, Limits limits) {
        Objects.requireNonNull(snapshot);
        Objects.requireNonNull(actors);
        Objects.requireNonNull(members);
        Objects.requireNonNull(separation);
        Objects.requireNonNull(limits);
        if (NativeRawQuery.ownerCallActive())
            return new Report(Status.REENTRANT, 0, 0);
        return verifyRawValue(snapshot, actors, members, duration, separation, limits)
            .checkedReport("RGN group stop bounds callback failed");
    }
    public static Report verify(AvoidanceSnapshot snapshot, ProofEpoch epoch, List<Member> members,
                                double duration, ProofLimits limits) {
        Objects.requireNonNull(epoch);
        Objects.requireNonNull(members);
        Objects.requireNonNull(limits);
        if (NativeRawQuery.ownerCallActive())
            return new Report(Status.REENTRANT, 0, 0);
        return verifySharedValue(GroupProof.snapshot(snapshot), epoch, members, duration, limits)
            .checkedReport("RGN group stop bounds callback failed");
    }
    private static native NativeProofResult verifyRawValue(Metadata snapshot, List<Actor> actors,
                                                           List<Member> members, double duration,
                                                           Separation separation, Limits limits);
    private static native NativeProofResult verifySharedValue(NativePopulation snapshot,
                                                              ProofEpoch epoch,
                                                              List<Member> members, double duration,
                                                              ProofLimits limits);
}

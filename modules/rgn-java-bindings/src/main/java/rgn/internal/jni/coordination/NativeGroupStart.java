// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.coordination;

import java.util.List;
import java.util.Objects;
import rgn.coordination.GroupStart.Member;
import rgn.internal.jni.motion.avoidance.NativePopulation;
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

/** Synchronous adaptation of public values to the kernel's actual command proof. */
public final class NativeGroupStart {
    private NativeGroupStart() {}
    public static Report verify(Metadata snapshot, List<Actor> actors, List<Member> members,
                                Separation separation, Limits limits) {
        Objects.requireNonNull(snapshot);
        Objects.requireNonNull(actors);
        Objects.requireNonNull(members);
        Objects.requireNonNull(separation);
        Objects.requireNonNull(limits);
        if (NativeRawQuery.ownerCallActive())
            return new Report(Status.REENTRANT, 0, 0);
        return verifyRawValue(snapshot, actors, members, separation, limits);
    }
    public static Report verify(AvoidanceSnapshot snapshot, ProofEpoch epoch, List<Member> members,
                                ProofLimits limits) {
        Objects.requireNonNull(epoch);
        Objects.requireNonNull(members);
        Objects.requireNonNull(limits);
        if (NativeRawQuery.ownerCallActive())
            return new Report(Status.REENTRANT, 0, 0);
        NativePopulation population;
        try {
            population = NativePopulation.nativeValue(snapshot);
        } catch (WrongThreadException failure) {
            throw new IllegalStateException("RGN avoidance snapshot belongs to another thread",
                                            failure);
        } catch (IllegalStateException failure) {
            throw new IllegalStateException("RGN avoidance snapshot is closed or engaged", failure);
        }
        return verifySharedValue(population, epoch, members, limits);
    }
    private static native Report verifyRawValue(Metadata snapshot, List<Actor> actors,
                                                List<Member> members, Separation separation,
                                                Limits limits);
    private static native Report verifySharedValue(NativePopulation snapshot, ProofEpoch epoch,
                                                   List<Member> members, ProofLimits limits);
}

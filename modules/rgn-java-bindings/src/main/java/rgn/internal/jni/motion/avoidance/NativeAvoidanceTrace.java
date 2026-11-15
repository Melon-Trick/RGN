// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.avoidance;

import java.util.List;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.motion.avoidance.AvoidanceSnapshot.Actor;
import rgn.motion.avoidance.AvoidanceSnapshot.Metadata;
import rgn.motion.avoidance.AvoidanceSnapshot.Separation;
import rgn.motion.avoidance.AvoidanceTrace.Trace;
import rgn.motion.avoidance.SeparationProof.Limits;
import rgn.motion.avoidance.SeparationProof.ProofEpoch;
import rgn.motion.avoidance.SeparationProof.ProofLimits;
import rgn.motion.avoidance.SeparationProof.Report;
import rgn.support.Status;

/** Call-local projections of the independent continuous trace proof. */
public final class NativeAvoidanceTrace {
    private NativeAvoidanceTrace() {}

    public static Report verify(Metadata snapshot, List<Actor> actors, Trace trace,
                                Separation separation, Limits limits) {
        if (NativeRawQuery.ownerCallActive())
            return new Report(Status.REENTRANT, 0, 0);
        return verifyRaw(snapshot, actors, trace, separation, limits).checkedReport();
    }

    public static Report verify(NativePopulation snapshot, ProofEpoch epoch, Trace trace,
                                ProofLimits limits) {
        if (NativeRawQuery.ownerCallActive())
            return new Report(Status.REENTRANT, 0, 0);
        return verifyShared(snapshot, epoch, trace, limits).checkedReport();
    }

    private record Result(Report report, Throwable failure) {
        private Report checkedReport() {
            if (failure != null)
                throw new IllegalStateException("RGN avoidance trace bounds callback failed",
                                                failure);
            return report;
        }
    }

    private static native Result verifyRaw(Metadata snapshot, List<Actor> actors, Trace trace,
                                           Separation separation, Limits limits);
    private static native Result verifyShared(NativePopulation snapshot, ProofEpoch epoch,
                                              Trace trace, ProofLimits limits);
}

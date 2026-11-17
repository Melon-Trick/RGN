// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.avoidance;

import java.util.List;
import java.util.Objects;
import rgn.internal.jni.motion.avoidance.NativeAvoidanceTrace;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.motion.avoidance.AvoidanceSnapshot.Actor;
import rgn.motion.avoidance.AvoidanceSnapshot.Metadata;
import rgn.motion.avoidance.AvoidanceSnapshot.Separation;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.avoidance.SeparationProof.BoundsQuery;
import rgn.motion.avoidance.SeparationProof.Limits;
import rgn.motion.avoidance.SeparationProof.ProofEpoch;
import rgn.motion.avoidance.SeparationProof.ProofLimits;
import rgn.motion.avoidance.SeparationProof.Report;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.support.Revision;

/** Verifies a host trajectory against a bounded snapshot of independent actors. */
public final class AvoidanceTrace {
    private AvoidanceTrace() {}

    /** The bounds query encloses the reference point over closed intervals relative to the observation. */
    public record Trace(Observation observation, Revision frame, State terminal, int actorIndex,
        double duration, double trackingError, BoundsQuery bounds) {
        public Trace {
            Objects.requireNonNull(bounds);
        }
    }

    /**
     * The caller supplies complete coverage and bounds all peers' displacement and hulls throughout
     * the horizon, including peers outside coverage. New actors cannot appear in the queried area.
     * Before publishing, the host validates world physics and compares the exact snapshot, clock
     * and observation. It applies the proved trace and submits receipts through the existing owner.
     * The snapshot, actors and bounds query are borrowed for this synchronous call.
     */
    public static Report verify(
        Metadata snapshot, List<Actor> actors, Trace trace, Separation separation, Limits limits) {
        return NativeAvoidanceTrace.verify(snapshot, actors, trace, separation, limits);
    }

    /** Borrows one observed population on its owner thread, under the same host publication contract. */
    public static Report verify(AvoidanceSnapshot snapshot, ProofEpoch epoch, Trace trace,
                                ProofLimits limits) {
        return NativeAvoidanceTrace.verify(NativePopulation.requireBuilt(snapshot), epoch, trace,
                                           limits);
    }

    /** Verifies simultaneous host trajectories in strictly increasing actor order.
     * At least two traces must start at the snapshot clock and use a common duration.
     * Before publication the host checks physics and compares the exact observations,
     * then applies the proved trajectories together and settles each authority's receipts. */
    public static Report verifyTogether(AvoidanceSnapshot snapshot, ProofEpoch epoch,
                                        List<Trace> traces, ProofLimits limits) {
        return NativeAvoidanceTrace.verifyTogether(NativePopulation.requireBuilt(snapshot), epoch,
                                                   Objects.requireNonNull(traces), limits);
    }
}

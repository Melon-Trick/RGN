// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.steering.modes;

import java.util.List;
import java.util.Optional;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.internal.jni.motion.steering.NativePopulationGuidance;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.movement.Observation;
import rgn.support.Revision;
import rgn.support.Status;

/** Local steering preferences for a host-defined group in an observed population. */
public final class Flock {
    public record Influence(double radius, double weight) {}

    public record Settings(Influence separation, Influence cohesion, Influence alignment,
        double separationSpeed, double cohesionSpeed) {}

    /** Group IDs are unsigned 64-bit patterns in snapshot actor order. Zero means unassigned. */
    public record Membership(Revision population, long[] groups) {}

    public record Request(int actorIndex, Observation observed, Revision frame,
        Membership membership, Settings settings) {}

    public record
        ActorRequest(int actorIndex, Observation observed, Revision frame, Settings settings) {}

    public record Limits(long work, long maximumGroupBytes, long maximumScratchBytes,
        long maximumCandidates, long maximumWireBytes) {
        public Limits {
            if (work < 0 || maximumGroupBytes < 0 || maximumScratchBytes < 0
                || maximumCandidates < 0 || maximumWireBytes < 0) {
                throw new IllegalArgumentException("Flock limits must be nonnegative");
            }
        }
    }

    public record Preferences(Optional<Vec3> separation, Optional<Vec3> cohesion,
        Optional<Vec3> alignment, Optional<Vec3> velocity) {}

    public record Outcome(Status status, Optional<Preferences> preferences, long candidates,
        long work, long wireBytes, long scratchPeakBytes) {}

    public record BatchLimits(Limits shared, int maximumRequests) {
        public BatchLimits {
            if (maximumRequests < 0) {
                throw new IllegalArgumentException("Maximum flock requests must be nonnegative");
            }
        }
    }

    /** One attempted request. Work excludes the encoding shared by the batch. */
    public record Evaluation(Status status, Optional<Preferences> preferences, long candidates,
        long work, long scratchPeakBytes) {}

    /** READY means all requests were attempted. Each evaluation carries its own status. */
    public record BatchOutcome(Status status, List<Evaluation> evaluations, int unprocessed,
        long work, long wireBytes, long scratchPeakBytes) {}

    private Flock() {}

    /** Borrow a snapshot on its owner thread and an unchanged group table for this invocation. */
    public static Outcome evaluate(AvoidanceSnapshot snapshot, Request request, Limits limits) {
        return NativePopulationGuidance.flock(NativePopulation.requireBuilt(snapshot), request,
                                              limits);
    }

    /**
     * Borrow one unchanged membership and request list for a synchronous batch on the snapshot's owner thread.
     * Stops after the first work-limit refusal. The remaining suffix is reported as unprocessed.
     */
    public static BatchOutcome evaluateBatch(AvoidanceSnapshot snapshot, Membership membership,
                                             List<ActorRequest> requests, BatchLimits limits) {
        return NativePopulationGuidance.flockBatch(NativePopulation.requireBuilt(snapshot),
                                                   membership, requests, limits);
    }
}

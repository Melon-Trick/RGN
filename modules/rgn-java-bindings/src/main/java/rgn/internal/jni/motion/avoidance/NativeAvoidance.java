// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.avoidance;
import java.util.Objects;
import java.util.Optional;
import java.util.List;
import rgn.coordination.PhaseCoordination;
import rgn.internal.jni.movement.NativeEngagement;
import rgn.internal.jni.movement.BoundEngagement;
import rgn.movement.MovementEngagement;
import rgn.support.Revision;
import rgn.geometry.Vec3;

/** Data borrowed for one actual native phase attempt. No Java avoidance calculation. */
public final class NativeAvoidance {
    private NativeAvoidance() {}
    public record VelocityPlane(Vec3 normal, double offset, double maximumResidual) {
        public VelocityPlane { Objects.requireNonNull(normal); }
    }
    /** Explicitly independent peers: no engagement, contingency or coordinated permit implied. */
    public record Independent(NativePopulation population, long selfIndex,
                              boolean selfHullCoversPhase, Optional<VelocityPlane> velocityPlane) {
        public Independent {
            Objects.requireNonNull(population);
            Objects.requireNonNull(velocityPlane);
            if (selfIndex < 0)
                throw new IllegalArgumentException("Negative self index");
        }
    }
    /** A sealed snapshot or actual execution owner; native code rejects foreign implementations. */
    public interface EngagementSource {}
    /** Borrowed applied engagement. Branch and window are mutually exclusive, checked natively. */
    public record Commitment(long neighborIndex, EngagementSource engagement, double trackingError,
                             Optional<NativeContingencies.Branch> branch,
                             Optional<NativeContingencies.Window> window) {
        public Commitment(long neighborIndex, NativeEngagement engagement, double trackingError,
                          Optional<NativeContingencies.Branch> branch,
                          Optional<NativeContingencies.Window> window) {
            this(neighborIndex, (EngagementSource)engagement, trackingError, branch, window);
        }
        public static Commitment observed(long neighborIndex, MovementEngagement engagement,
                                          double trackingError,
                                          Optional<NativeContingencies.Branch> branch,
                                          Optional<NativeContingencies.Window> window) {
            return new Commitment(neighborIndex, BoundEngagement.nativeSnapshot(engagement),
                                  trackingError, branch, window);
        }
        public Commitment {
            Objects.requireNonNull(engagement);
            Objects.requireNonNull(branch);
            Objects.requireNonNull(window);
        }
    }
    public record Peer(long body, Revision execution, long observationVersion, long receiptSequence,
                       double trackingError, Optional<Revision> contingency) {
        public Peer {
            Objects.requireNonNull(execution);
            Objects.requireNonNull(contingency);
        }
    }
    /** Host-issued declaration, NOT a kernel certificate or a physical permit registration. */
    public record
        Permit(Revision revision, Revision population, Revision frame, long body,
               long observationVersion, double sampledAt, double duration, List<Peer> peers) {
        public Permit {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(population);
            Objects.requireNonNull(frame);
            Objects.requireNonNull(peers);
        }
    }
    /** Logical input and callback payload caps, under the execution owner's actual PMR/grant. */
    public record Limits(long maximumPeers, long maximumBranches, long maximumInputBytes,
                         long maximumCallbackBytes) {
        public Limits {
            if (maximumPeers < 0 || maximumBranches < 0 || maximumInputBytes < 0 ||
                maximumCallbackBytes < 0)
                throw new IllegalArgumentException("Negative coordinated input cap");
        }
    }
    /** All lists/descriptions and callback behavior must stay immutable during the synchronous call. */
    public record
        Coordinated(NativePopulation population, long selfIndex, boolean selfHullCoversPhase,
                    Optional<VelocityPlane> velocityPlane, List<Commitment> commitments,
                    Optional<Permit> permit, Limits limits) {
        public Coordinated {
            Objects.requireNonNull(population);
            Objects.requireNonNull(velocityPlane);
            Objects.requireNonNull(commitments);
            Objects.requireNonNull(permit);
            Objects.requireNonNull(limits);
        }
    }
    /** The public permit names each applied peer and its evidence in the same record. */
    public record
        PermitAttempt(NativePopulation population, long selfIndex, boolean selfHullCoversPhase,
                      Optional<VelocityPlane> velocityPlane, PhaseCoordination.Permit permit) {
        public PermitAttempt {
            Objects.requireNonNull(population);
            Objects.requireNonNull(velocityPlane);
            Objects.requireNonNull(permit);
            if (selfIndex < 0)
                throw new IllegalArgumentException("Negative self index");
        }
    }
}

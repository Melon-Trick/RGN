// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.avoidance;

import rgn.geometry.Bounds;
import rgn.support.Revision;
import rgn.support.Status;

/** Shared proof inputs/results and host sweep contract; does not own a population or authority. */
public final class SeparationProof {
    private SeparationProof() {}

    /** The current revisions under which the host will compare and apply the proved commands. */
    public record ProofEpoch(Revision world, Revision population, Revision frame) {}

    /** Per-attempt limits. Snapshot construction and resident storage have separate limits. */
    public record ProofLimits(long work, long maximumBytes, long maximumMembers,
        long maximumNeighbors, int maximumSubdivision) {
        public ProofLimits {
            if (work < 0 || maximumBytes < 0 || maximumMembers < 0 || maximumNeighbors < 0
                || maximumSubdivision < 0) {
                throw new IllegalArgumentException("Group proof limits must be nonnegative");
            }
        }
    }

    public record Limits(long work, long maximumBytes, long maximumActors, long maximumLeafActors,
        long maximumMembers, long maximumNeighbors, int maximumSubdivision) {
        public Limits {
            if (work < 0 || maximumBytes < 0 || maximumActors < 0 || maximumLeafActors < 0
                || maximumMembers < 0 || maximumNeighbors < 0 || maximumSubdivision < 0) {
                throw new IllegalArgumentException("Group start limits must be nonnegative");
            }
        }
    }

    public record Report(Status status, long work, long peakBytes) {}

    @FunctionalInterface
    public interface BoundsQuery {
        /** Enclose the reference point over the closed, phase-relative interval, including the hold. */
        BoundsResult bounds(double begin, double end, long availableWork);
    }

    public record BoundsResult(Status status, Bounds bounds, long work) {}
}

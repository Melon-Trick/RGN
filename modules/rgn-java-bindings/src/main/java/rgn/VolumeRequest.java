// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.List;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.movement.CubicMovement;
import rgn.movement.State;
import rgn.movement.preparation.PreparationLimits;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;

/** Positions and velocities are local. Input lists are borrowed for the call to open. */
public record VolumeRequest(Revision world, Revision request, long body, Domain domain,
                            Vec3 gravity, State start, State goal, List<Variant> variants,
                            List<Move> moves, Settings settings, Limits limits) {
    /** Origin locates the domain for host-side conversions. */
    public record Domain(Vec3 origin, Bounds localBounds, int maximumDepth) {
        public Domain {
            if (maximumDepth < 0) {
                throw new IllegalArgumentException("Depth must be nonnegative");
            }
        }
    }

    public record Variant(Vec3 velocity, long hostState) {}

    public record Move(CubicMovement movement, double maximumControlAcceleration) {}

    public record Settings(SearchStrategy strategy, PreparationSettings execution) {}

    /** Geometry and source quotas for an attempt that uses a resolved profile. */
    public record AttemptLimits(long work, long inputBytes, long volumeTemporaryBytes, long volumeRetainedBytes,
                                long volumeCells, long sourceBytes, long sourceScratchBytes, long proposalsPerState) {
        public AttemptLimits {
            if (work < 0 || inputBytes < 0 || volumeTemporaryBytes < 0 || volumeRetainedBytes < 0
                || volumeCells < 0 || sourceBytes < 0 || sourceScratchBytes < 0 || proposalsPerState < 0) {
                throw new IllegalArgumentException("Volume attempt limits must be nonnegative");
            }
        }
    }

    public record Attempt(Revision world, Revision request, long body, Domain domain, Vec3 gravity,
                          State start, State goal, List<Variant> variants, AttemptLimits limits) {
        public Attempt {
            variants = List.copyOf(variants);
        }
    }

    public record Limits(PreparationLimits preparation, long volumeTemporaryBytes,
                         long volumeRetainedBytes, long volumeCells, long sourceBytes,
                         long sourceScratchBytes, long proposalsPerState, long searchStates,
                         long queueEntries, long searchBytes, long pathBytes) {
        public Limits {
            if (volumeTemporaryBytes < 0 || volumeRetainedBytes < 0 || volumeCells < 0
                || sourceBytes < 0 || sourceScratchBytes < 0 || proposalsPerState < 0
                || searchStates < 0 || queueEntries < 0 || searchBytes < 0 || pathBytes < 0) {
                throw new IllegalArgumentException("Limits must be nonnegative");
            }
        }
    }
}

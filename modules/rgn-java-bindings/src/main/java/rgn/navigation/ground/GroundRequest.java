// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.ground;

import java.util.List;
import rgn.geometry.Bounds;
import rgn.geometry.Triangle;
import rgn.geometry.Vec3;
import rgn.movement.CubicMovement;
import rgn.movement.State;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;

/** World-space triangles and states are consumed synchronously when opening a plan. */
public record GroundRequest(Revision world, Revision request, long body, Mesh mesh, Vec3 gravity,
    State start, State goal, List<CubicMovement> moves, Settings settings, Limits limits) {
    public enum Up { POSITIVE_X, POSITIVE_Y, POSITIVE_Z, NEGATIVE_X, NEGATIVE_Y, NEGATIVE_Z }

    /** The mesh frame converts world-space triangles into its declared local bounds. */
    public record Mesh(List<Triangle> triangles, Vec3 origin, Up up, Bounds localBounds,
        double cellSize, double cellHeight, double bodyHeight, double bodyRadius, double climb,
        double inputError, float slopeDegrees, float contourErrorCells, int edgeLengthCells,
        int minimumRegionCells, int mergeRegionCells, int verticesPerPolygon) {}

    public record Settings(SearchStrategy strategy, double edgeSpacing, double projectionDistance,
        double positionError, double velocityError, double timeError, double maximumStep) {}

    public record Limits(long work, long inputBytes, long meshTemporaryBytes,
        long meshRetainedBytes, long meshCells, long sourceStates, long sourceBytes,
        long searchStates, long queueEntries, long searchBytes, long pathBytes, long checkBytes,
        long sequencePhases, long sequenceScratchBytes, long sequenceBytes, long samplingBytes,
        long movementChoices) {
        public Limits {
            if (work < 0 || inputBytes < 0 || meshTemporaryBytes < 0 || meshRetainedBytes < 0
                || meshCells < 0 || sourceStates < 0 || sourceBytes < 0 || searchStates < 0
                || queueEntries < 0 || searchBytes < 0 || pathBytes < 0 || checkBytes < 0
                || sequencePhases < 0 || sequenceScratchBytes < 0 || sequenceBytes < 0
                || samplingBytes < 0 || movementChoices < 0) {
                throw new IllegalArgumentException("Limits must be nonnegative");
            }
        }
    }

    public record Attempt(Revision world, Revision request, long body, Mesh mesh, Vec3 gravity,
        State initial, State terminal) {}

    public record AttemptLimits(long work, long inputBytes, long meshTemporaryBytes,
        long meshRetainedBytes, long meshCells) {
        public AttemptLimits {
            if (work < 0 || inputBytes < 0 || meshTemporaryBytes < 0 || meshRetainedBytes < 0
                || meshCells < 0) {
                throw new IllegalArgumentException("Ground attempt limits must be nonnegative");
            }
        }

        public static AttemptLimits from(Limits limits) {
            return new AttemptLimits(limits.work(), limits.inputBytes(),
                limits.meshTemporaryBytes(), limits.meshRetainedBytes(), limits.meshCells());
        }
    }
}

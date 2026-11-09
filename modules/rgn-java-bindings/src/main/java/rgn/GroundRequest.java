// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.List;
import rgn.geometry.Bounds;
import rgn.geometry.Triangle;
import rgn.geometry.Vec3;
import rgn.internal.ffm.RgnNative;
import rgn.movement.CubicMovement;
import rgn.movement.State;
import rgn.support.Revision;

/** World-space triangles and states are consumed synchronously when opening a plan. */
public record GroundRequest(Revision world, Revision request, long body, Mesh mesh, Vec3 gravity,
    State start, State goal, List<CubicMovement> moves, Settings settings, Limits limits) {
    public enum Up {
        POSITIVE_X(RgnNative.rgnPositiveX()),
        POSITIVE_Y(RgnNative.rgnPositiveY()),
        POSITIVE_Z(RgnNative.rgnPositiveZ()),
        NEGATIVE_X(RgnNative.rgnNegativeX()),
        NEGATIVE_Y(RgnNative.rgnNegativeY()),
        NEGATIVE_Z(RgnNative.rgnNegativeZ());

        final int wire;

        Up(int wire) {
            this.wire = wire;
        }
    }

    public enum Strategy {
        A_STAR(RgnNative.rgnAStar()),
        DIJKSTRA(RgnNative.rgnDijkstra());

        final int wire;

        Strategy(int wire) {
            this.wire = wire;
        }
    }

    /** The mesh frame converts world-space triangles into its declared local bounds. */
    public record Mesh(List<Triangle> triangles, Vec3 origin, Up up, Bounds localBounds,
        double cellSize, double cellHeight, double bodyHeight, double bodyRadius, double climb,
        double inputError, float slopeDegrees, float contourErrorCells, int edgeLengthCells,
        int minimumRegionCells, int mergeRegionCells, int verticesPerPolygon) {}

    public record Settings(Strategy strategy, double edgeSpacing, double projectionDistance,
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
}

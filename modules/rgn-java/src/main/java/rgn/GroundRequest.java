// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.List;
import java.util.OptionalLong;
import rgn.internal.ffm.RgnNative;

/** World-space triangles and states are consumed synchronously when opening a plan. */
public record GroundRequest(Revision world, Revision request, long body, Mesh mesh,
                            Vec3 gravity, State start, State goal, List<Move> moves,
                            Settings settings, Limits limits) {
    public record Revision(long identity, long revision) {}
    public record Vec3(double x, double y, double z) {}
    public record Bounds(Vec3 minimum, Vec3 maximum) {}
    public record Triangle(Vec3 a, Vec3 b, Vec3 c) {}
    public record State(Vec3 position, Vec3 velocity, OptionalLong support, long hostState) {}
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

    public enum Metric {
        SPATIAL(RgnNative.rgnSpatial()),
        GRAVITY_PLANE(RgnNative.rgnGravityPlane());

        final int wire;

        Metric(int wire) {
            this.wire = wire;
        }
    }

    public enum Contact {
        CONTINUOUS_SUPPORT(RgnNative.rgnContinuousSupport()),
        ENDPOINT_SUPPORT(RgnNative.rgnEndpointSupport()),
        TAKEOFF_AND_LANDING(RgnNative.rgnTakeoffAndLanding());

        final int wire;

        Contact(int wire) {
            this.wire = wire;
        }
    }

    public enum EndpointSupport {
        ANY(RgnNative.rgnSupportAny()),
        REQUIRED(RgnNative.rgnSupportRequired()),
        FORBIDDEN(RgnNative.rgnSupportForbidden());

        final int wire;

        EndpointSupport(int wire) {
            this.wire = wire;
        }
    }

    /** The mesh frame converts world-space triangles into its declared local bounds. */
    public record Mesh(List<Triangle> triangles, Vec3 origin, Up up, Bounds localBounds,
                       double cellSize, double cellHeight, double bodyHeight, double bodyRadius,
                       double climb, double inputError, float slopeDegrees, float contourErrorCells,
                       int edgeLengthCells, int minimumRegionCells, int mergeRegionCells,
                       int verticesPerPolygon) {}

    public record Move(Revision model, double speed, double acceleration, double range,
                       double maximumDuration, double generationDistance, double duration,
                       double costPerSecond, double fixedCost, int priority,
                       Metric metric, Contact contact, EndpointSupport endpoints) {}

    public record Settings(Strategy strategy, double edgeSpacing, double projectionDistance,
                           double positionError, double velocityError, double timeError,
                           double maximumStep) {}

    public record Limits(long work, long inputBytes, long meshTemporaryBytes, long meshRetainedBytes,
                         long meshCells, long sourceStates, long sourceBytes, long searchStates,
                         long queueEntries, long searchBytes, long pathBytes, long checkBytes,
                         long sequencePhases, long sequenceScratchBytes, long sequenceBytes,
                         long samplingBytes, long movementChoices) {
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

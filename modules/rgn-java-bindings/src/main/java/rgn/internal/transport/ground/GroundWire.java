// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.ground;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import rgn.geometry.Triangle;
import rgn.internal.ffm.RgnGroundInput;
import rgn.internal.ffm.RgnMove;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnTriangle;
import rgn.internal.transport.BindingFailures;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.search.SearchWire;
import rgn.movement.CubicMovement;
import rgn.navigation.ground.GroundRequest;

public final class GroundWire {
    private GroundWire() {}

    public static Geometry geometry(GroundRequest request) {
        var triangles = request.mesh().triangles();
        var moves = request.moves();
        var geometry = new Geometry(triangles, moves, triangles.size(), moves.size());
        if (geometry.wireBytes() > request.limits().inputBytes()
            || geometry.moveCount() > request.limits().movementChoices()) {
            throw BindingFailures.inputLimit();
        }
        return geometry;
    }

    public record Geometry(
        List<Triangle> triangles, List<CubicMovement> moves, int triangleCount, int moveCount) {
        public long wireBytes() {
            return RgnTriangle.sizeof() * triangleCount + RgnMove.sizeof() * moveCount;
        }

        public MemorySegment triangles(Arena call) {
            var output = RgnTriangle.allocateArray(triangleCount, call);
            int index = 0;
            for (var triangle : triangles) {
                GeometryWire.write(RgnTriangle.asSlice(output, index++), triangle);
            }
            MovementWire.requireSize(index, triangleCount);
            return output;
        }

        public MemorySegment moves(Arena call) {
            return MovementWire.moves(call, moves, moveCount);
        }
    }

    public static MemorySegment input(Arena arena, GroundRequest request) {
        var output = RgnGroundInput.allocate(arena);
        writeInput(output, request);
        return output;
    }

    public static void writeInput(MemorySegment output, GroundRequest request) {
        var mesh = request.mesh();
        var settings = request.settings();
        var limits = request.limits();
        GeometryWire.write(RgnGroundInput.world(output), request.world());
        GeometryWire.write(RgnGroundInput.request(output), request.request());
        writeMesh(output, mesh);
        GeometryWire.write(RgnGroundInput.gravity(output), request.gravity());
        GeometryWire.write(RgnGroundInput.initial(output), request.start());
        GeometryWire.write(RgnGroundInput.terminal(output), request.goal());
        RgnGroundInput.body(output, request.body());
        RgnGroundInput.strategy(output, SearchWire.strategy(settings.strategy()));
        RgnGroundInput.edgeSpacing(output, settings.edgeSpacing());
        RgnGroundInput.projectionDistance(output, settings.projectionDistance());
        RgnGroundInput.positionError(output, settings.positionError());
        RgnGroundInput.velocityError(output, settings.velocityError());
        RgnGroundInput.timeError(output, settings.timeError());
        RgnGroundInput.maximumStep(output, settings.maximumStep());
        RgnGroundInput.work(output, limits.work());
        RgnGroundInput.inputBytes(output, limits.inputBytes());
        RgnGroundInput.meshTemporaryBytes(output, limits.meshTemporaryBytes());
        RgnGroundInput.meshRetainedBytes(output, limits.meshRetainedBytes());
        RgnGroundInput.meshCells(output, limits.meshCells());
        RgnGroundInput.sourceStates(output, limits.sourceStates());
        RgnGroundInput.sourceBytes(output, limits.sourceBytes());
        RgnGroundInput.searchStates(output, limits.searchStates());
        RgnGroundInput.queueEntries(output, limits.queueEntries());
        RgnGroundInput.searchBytes(output, limits.searchBytes());
        RgnGroundInput.pathBytes(output, limits.pathBytes());
        RgnGroundInput.checkBytes(output, limits.checkBytes());
        RgnGroundInput.sequencePhases(output, limits.sequencePhases());
        RgnGroundInput.sequenceScratchBytes(output, limits.sequenceScratchBytes());
        RgnGroundInput.sequenceBytes(output, limits.sequenceBytes());
        RgnGroundInput.samplingBytes(output, limits.samplingBytes());
        RgnGroundInput.movementChoices(output, limits.movementChoices());
    }

    public static void writeMesh(MemorySegment output, GroundRequest.Mesh mesh) {
        GeometryWire.write(RgnGroundInput.origin(output), mesh.origin());
        GeometryWire.write(RgnGroundInput.localBounds(output), mesh.localBounds());
        RgnGroundInput.up(output, up(mesh.up()));
        RgnGroundInput.cellSize(output, mesh.cellSize());
        RgnGroundInput.cellHeight(output, mesh.cellHeight());
        RgnGroundInput.bodyHeight(output, mesh.bodyHeight());
        RgnGroundInput.bodyRadius(output, mesh.bodyRadius());
        RgnGroundInput.climb(output, mesh.climb());
        RgnGroundInput.inputError(output, mesh.inputError());
        RgnGroundInput.slopeDegrees(output, mesh.slopeDegrees());
        RgnGroundInput.contourErrorCells(output, mesh.contourErrorCells());
        RgnGroundInput.edgeLengthCells(output, mesh.edgeLengthCells());
        RgnGroundInput.minimumRegionCells(output, mesh.minimumRegionCells());
        RgnGroundInput.mergeRegionCells(output, mesh.mergeRegionCells());
        RgnGroundInput.verticesPerPolygon(output, mesh.verticesPerPolygon());
    }

    // Six closed axis codes: O(1), no allocation. Java enum order is not an ABI.
    public static int up(GroundRequest.Up value) {
        return switch (value) {
            case POSITIVE_X -> RgnNative.rgnPositiveX();
            case POSITIVE_Y -> RgnNative.rgnPositiveY();
            case POSITIVE_Z -> RgnNative.rgnPositiveZ();
            case NEGATIVE_X -> RgnNative.rgnNegativeX();
            case NEGATIVE_Y -> RgnNative.rgnNegativeY();
            case NEGATIVE_Z -> RgnNative.rgnNegativeZ();
        };
    }
}

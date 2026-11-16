// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.ground;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import rgn.internal.ffm.RgnGroundProfileRequest;
import rgn.internal.ffm.RgnGroundProfileSource;
import rgn.internal.transport.GeometryWire;
import rgn.navigation.ground.GroundRequest.Attempt;
import rgn.navigation.ground.GroundRequest.AttemptLimits;
import rgn.navigation.profile.NavigationProfile;

public final class GroundProfileWire {
    private GroundProfileWire() {}

    public static MemorySegment request(Arena call, Attempt attempt, AttemptLimits limits) {
        var output = RgnGroundProfileRequest.allocate(call);
        writeRequest(output, attempt, limits);
        return output;
    }

    public static void writeSource(MemorySegment output, NavigationProfile.GroundSource source) {
        RgnGroundProfileSource.edgeSpacing(output, source.edgeSpacing());
        RgnGroundProfileSource.projectionDistance(output, source.projectionDistance());
        RgnGroundProfileSource.sourceStates(output, source.states());
        RgnGroundProfileSource.sourceBytes(output, source.bytes());
    }

    public static void writeRequest(MemorySegment output, Attempt attempt, AttemptLimits limits) {
        var mesh = attempt.mesh();
        GeometryWire.write(RgnGroundProfileRequest.world(output), attempt.world());
        GeometryWire.write(RgnGroundProfileRequest.request(output), attempt.request());
        GeometryWire.write(RgnGroundProfileRequest.origin(output), mesh.origin());
        GeometryWire.write(RgnGroundProfileRequest.gravity(output), attempt.gravity());
        GeometryWire.write(RgnGroundProfileRequest.localBounds(output), mesh.localBounds());
        GeometryWire.write(RgnGroundProfileRequest.initial(output), attempt.initial());
        GeometryWire.write(RgnGroundProfileRequest.terminal(output), attempt.terminal());
        RgnGroundProfileRequest.body(output, attempt.body());
        RgnGroundProfileRequest.up(output, GroundWire.up(mesh.up()));
        RgnGroundProfileRequest.cellSize(output, mesh.cellSize());
        RgnGroundProfileRequest.cellHeight(output, mesh.cellHeight());
        RgnGroundProfileRequest.bodyHeight(output, mesh.bodyHeight());
        RgnGroundProfileRequest.bodyRadius(output, mesh.bodyRadius());
        RgnGroundProfileRequest.climb(output, mesh.climb());
        RgnGroundProfileRequest.inputError(output, mesh.inputError());
        RgnGroundProfileRequest.slopeDegrees(output, mesh.slopeDegrees());
        RgnGroundProfileRequest.contourErrorCells(output, mesh.contourErrorCells());
        RgnGroundProfileRequest.edgeLengthCells(output, mesh.edgeLengthCells());
        RgnGroundProfileRequest.minimumRegionCells(output, mesh.minimumRegionCells());
        RgnGroundProfileRequest.mergeRegionCells(output, mesh.mergeRegionCells());
        RgnGroundProfileRequest.verticesPerPolygon(output, mesh.verticesPerPolygon());
        RgnGroundProfileRequest.work(output, limits.work());
        RgnGroundProfileRequest.inputBytes(output, limits.inputBytes());
        RgnGroundProfileRequest.meshTemporaryBytes(output, limits.meshTemporaryBytes());
        RgnGroundProfileRequest.meshRetainedBytes(output, limits.meshRetainedBytes());
        RgnGroundProfileRequest.meshCells(output, limits.meshCells());
    }
}

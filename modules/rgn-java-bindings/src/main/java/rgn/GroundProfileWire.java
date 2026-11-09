// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import rgn.GroundProfileHandle.Attempt;
import rgn.GroundProfileHandle.AttemptLimits;
import rgn.GroundProfileHandle.SetupLimits;
import rgn.GroundRequest.Limits;
import rgn.GroundRequest.Settings;
import rgn.internal.ffm.RgnGroundProfileInput;
import rgn.internal.ffm.RgnGroundProfileRequest;
import rgn.internal.ffm.RgnGroundProfileSource;
import rgn.internal.transport.search.SearchWire;
import rgn.navigation.profile.NavigationProfile;
import rgn.support.Revision;

final class GroundProfileWire {
    private GroundProfileWire() {}

    static MemorySegment settings(Arena call, Revision profile, Revision catalogue,
        Settings settings, Limits limits, SetupLimits setup) {
        var output = RgnGroundProfileInput.allocate(call);
        GroundWire.write(RgnGroundProfileInput.profile(output), profile);
        GroundWire.write(RgnGroundProfileInput.catalogue(output), catalogue);
        RgnGroundProfileInput.strategy(output, SearchWire.strategy(settings.strategy()));
        RgnGroundProfileInput.edgeSpacing(output, settings.edgeSpacing());
        RgnGroundProfileInput.projectionDistance(output, settings.projectionDistance());
        RgnGroundProfileInput.positionError(output, settings.positionError());
        RgnGroundProfileInput.velocityError(output, settings.velocityError());
        RgnGroundProfileInput.timeError(output, settings.timeError());
        RgnGroundProfileInput.maximumStep(output, settings.maximumStep());
        RgnGroundProfileInput.sourceStates(output, limits.sourceStates());
        RgnGroundProfileInput.sourceBytes(output, limits.sourceBytes());
        RgnGroundProfileInput.searchStates(output, limits.searchStates());
        RgnGroundProfileInput.queueEntries(output, limits.queueEntries());
        RgnGroundProfileInput.searchBytes(output, limits.searchBytes());
        RgnGroundProfileInput.pathBytes(output, limits.pathBytes());
        RgnGroundProfileInput.checkBytes(output, limits.checkBytes());
        RgnGroundProfileInput.sequencePhases(output, limits.sequencePhases());
        RgnGroundProfileInput.sequenceScratchBytes(output, limits.sequenceScratchBytes());
        RgnGroundProfileInput.sequenceBytes(output, limits.sequenceBytes());
        RgnGroundProfileInput.samplingBytes(output, limits.samplingBytes());
        RgnGroundProfileInput.work(output, setup.work());
        RgnGroundProfileInput.inputBytes(output, setup.inputBytes());
        RgnGroundProfileInput.movementEntries(output, limits.movementChoices());
        RgnGroundProfileInput.movementKeyBytes(output, setup.keyBytes());
        RgnGroundProfileInput.catalogueBytes(output, setup.catalogueBytes());
        RgnGroundProfileInput.selectionBytes(output, setup.selectionBytes());
        return output;
    }

    static MemorySegment request(Arena call, Attempt attempt, AttemptLimits limits) {
        var output = RgnGroundProfileRequest.allocate(call);
        writeRequest(output, attempt, limits);
        return output;
    }

    static void writeSource(MemorySegment output, NavigationProfile.GroundSource source) {
        RgnGroundProfileSource.edgeSpacing(output, source.edgeSpacing());
        RgnGroundProfileSource.projectionDistance(output, source.projectionDistance());
        RgnGroundProfileSource.sourceStates(output, source.states());
        RgnGroundProfileSource.sourceBytes(output, source.bytes());
    }

    static void writeRequest(MemorySegment output, Attempt attempt, AttemptLimits limits) {
        var mesh = attempt.mesh();
        GroundWire.write(RgnGroundProfileRequest.world(output), attempt.world());
        GroundWire.write(RgnGroundProfileRequest.request(output), attempt.request());
        GroundWire.write(RgnGroundProfileRequest.origin(output), mesh.origin());
        GroundWire.write(RgnGroundProfileRequest.gravity(output), attempt.gravity());
        GroundWire.write(RgnGroundProfileRequest.localBounds(output), mesh.localBounds());
        GroundWire.write(RgnGroundProfileRequest.initial(output), attempt.initial());
        GroundWire.write(RgnGroundProfileRequest.terminal(output), attempt.terminal());
        RgnGroundProfileRequest.body(output, attempt.body());
        RgnGroundProfileRequest.up(output, mesh.up().wire);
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

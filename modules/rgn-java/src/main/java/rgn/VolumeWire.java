// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import rgn.VolumeRequest.Move;
import rgn.VolumeRequest.Variant;
import rgn.internal.ffm.RgnVolumeInput;
import rgn.internal.ffm.RgnVolumeMove;
import rgn.internal.ffm.RgnVolumeVariant;

final class VolumeWire {
    private VolumeWire() {}

    static MemorySegment input(Arena arena, VolumeRequest request) {
        var output = RgnVolumeInput.allocate(arena);
        var domain = request.domain();
        var settings = request.settings();
        var execution = settings.execution();
        var limits = request.limits();
        var preparation = limits.preparation();
        GroundWire.write(RgnVolumeInput.world(output), request.world());
        GroundWire.write(RgnVolumeInput.request(output), request.request());
        GroundWire.write(RgnVolumeInput.origin(output), domain.origin());
        GroundWire.write(RgnVolumeInput.gravity(output), request.gravity());
        GroundWire.write(RgnVolumeInput.localBounds(output), domain.localBounds());
        GroundWire.write(RgnVolumeInput.initial(output), request.start());
        GroundWire.write(RgnVolumeInput.terminal(output), request.goal());
        RgnVolumeInput.body(output, request.body());
        RgnVolumeInput.maximumDepth(output, domain.maximumDepth());
        RgnVolumeInput.strategy(output, settings.strategy().wire);
        RgnVolumeInput.positionError(output, execution.positionError());
        RgnVolumeInput.velocityError(output, execution.velocityError());
        RgnVolumeInput.timeError(output, execution.timeError());
        RgnVolumeInput.maximumStep(output, execution.maximumStep());
        RgnVolumeInput.work(output, preparation.work());
        RgnVolumeInput.inputBytes(output, preparation.inputBytes());
        RgnVolumeInput.volumeTemporaryBytes(output, limits.volumeTemporaryBytes());
        RgnVolumeInput.volumeRetainedBytes(output, limits.volumeRetainedBytes());
        RgnVolumeInput.volumeCells(output, limits.volumeCells());
        RgnVolumeInput.sourceBytes(output, limits.sourceBytes());
        RgnVolumeInput.sourceScratchBytes(output, limits.sourceScratchBytes());
        RgnVolumeInput.proposalsPerState(output, limits.proposalsPerState());
        RgnVolumeInput.searchStates(output, limits.searchStates());
        RgnVolumeInput.queueEntries(output, limits.queueEntries());
        RgnVolumeInput.searchBytes(output, limits.searchBytes());
        RgnVolumeInput.pathBytes(output, limits.pathBytes());
        RgnVolumeInput.checkBytes(output, preparation.checkBytes());
        RgnVolumeInput.sequencePhases(output, preparation.sequencePhases());
        RgnVolumeInput.sequenceScratchBytes(output, preparation.sequenceScratchBytes());
        RgnVolumeInput.sequenceBytes(output, preparation.sequenceBytes());
        RgnVolumeInput.samplingBytes(output, preparation.samplingBytes());
        RgnVolumeInput.movementChoices(output, preparation.movementChoices());
        return output;
    }

    static void write(MemorySegment output, Variant value) {
        GroundWire.write(RgnVolumeVariant.velocity(output), value.velocity());
        RgnVolumeVariant.hostState(output, value.hostState());
    }

    static void write(MemorySegment output, Move value) {
        GroundWire.write(RgnVolumeMove.movement(output), value.movement());
        RgnVolumeMove.maximumControlAcceleration(output, value.maximumControlAcceleration());
    }
}

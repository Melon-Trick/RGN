// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.volume;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import rgn.internal.ffm.RgnVolumeInput;
import rgn.internal.ffm.RgnVolumeMove;
import rgn.internal.ffm.RgnVolumeProfileRequest;
import rgn.internal.ffm.RgnVolumeVariant;
import rgn.internal.transport.BindingFailures;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.search.SearchWire;
import rgn.navigation.volume.VolumeRequest.Attempt;
import rgn.navigation.volume.VolumeRequest.Move;
import rgn.navigation.volume.VolumeRequest.Variant;
import rgn.navigation.volume.VolumeRequest;

public final class VolumeWire {
    private VolumeWire() {}

    public static Inputs inputs(VolumeRequest request) {
        var inputs = inputs(request.variants(), request.moves());
        var limits = request.limits().preparation();
        if (inputs.wireBytes() > limits.inputBytes()
            || inputs.moveCount() > limits.movementChoices()) {
            throw BindingFailures.inputLimit();
        }
        return inputs;
    }

    public static Inputs inputs(List<Variant> variants, List<Move> moves) {
        return new Inputs(variants, moves, variants.size(), moves.size());
    }

    // Copy V variants and M choices in O(V + M) time and temporary arena bytes.
    // Native conversion and retained source data have separate accounting.
    public record
        Inputs(List<Variant> variants, List<Move> moves, int variantCount, int moveCount) {
        public long wireBytes() {
            return RgnVolumeVariant.sizeof() * variantCount + RgnVolumeMove.sizeof() * moveCount;
        }

        public MemorySegment variants(Arena call) {
            var output = RgnVolumeVariant.allocateArray(variantCount, call);
            int index = 0;
            for (var variant : variants) {
                write(RgnVolumeVariant.asSlice(output, index++), variant);
            }
            requireSize(index, variantCount);
            return output;
        }

        public MemorySegment moves(Arena call) {
            var output = RgnVolumeMove.allocateArray(moveCount, call);
            int index = 0;
            for (var move : moves) {
                write(RgnVolumeMove.asSlice(output, index++), move);
            }
            requireSize(index, moveCount);
            return output;
        }
    }

    private static void requireSize(int actual, int expected) {
        if (actual != expected) {
            throw new IllegalArgumentException("Volume input lists changed during open");
        }
    }

    public static MemorySegment input(Arena arena, VolumeRequest request) {
        var output = RgnVolumeInput.allocate(arena);
        writeInput(output, request);
        return output;
    }

    public static void writeInput(MemorySegment output, VolumeRequest request) {
        var domain = request.domain();
        var settings = request.settings();
        var execution = settings.execution();
        var limits = request.limits();
        var preparation = limits.preparation();
        GeometryWire.write(RgnVolumeInput.world(output), request.world());
        GeometryWire.write(RgnVolumeInput.request(output), request.request());
        GeometryWire.write(RgnVolumeInput.origin(output), domain.origin());
        GeometryWire.write(RgnVolumeInput.gravity(output), request.gravity());
        GeometryWire.write(RgnVolumeInput.localBounds(output), domain.localBounds());
        GeometryWire.write(RgnVolumeInput.initial(output), request.start());
        GeometryWire.write(RgnVolumeInput.terminal(output), request.goal());
        RgnVolumeInput.body(output, request.body());
        RgnVolumeInput.maximumDepth(output, domain.maximumDepth());
        RgnVolumeInput.strategy(output, SearchWire.strategy(settings.strategy()));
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
    }

    public static void write(MemorySegment output, Variant value) {
        GeometryWire.write(RgnVolumeVariant.velocity(output), value.velocity());
        RgnVolumeVariant.hostState(output, value.hostState());
    }

    public static void write(MemorySegment output, Move value) {
        MovementWire.write(RgnVolumeMove.movement(output), value.movement());
        RgnVolumeMove.maximumControlAcceleration(output, value.maximumControlAcceleration());
    }
    public static MemorySegment profileRequest(Arena call, Attempt attempt) {
        var output = RgnVolumeProfileRequest.allocate(call);
        var domain = attempt.domain();
        var limits = attempt.limits();
        GeometryWire.write(RgnVolumeProfileRequest.world(output), attempt.world());
        GeometryWire.write(RgnVolumeProfileRequest.request(output), attempt.request());
        GeometryWire.write(RgnVolumeProfileRequest.origin(output), domain.origin());
        GeometryWire.write(RgnVolumeProfileRequest.gravity(output), attempt.gravity());
        GeometryWire.write(RgnVolumeProfileRequest.localBounds(output), domain.localBounds());
        GeometryWire.write(RgnVolumeProfileRequest.initial(output), attempt.start());
        GeometryWire.write(RgnVolumeProfileRequest.terminal(output), attempt.goal());
        RgnVolumeProfileRequest.body(output, attempt.body());
        RgnVolumeProfileRequest.maximumDepth(output, domain.maximumDepth());
        RgnVolumeProfileRequest.work(output, limits.work());
        RgnVolumeProfileRequest.inputBytes(output, limits.inputBytes());
        RgnVolumeProfileRequest.volumeTemporaryBytes(output, limits.volumeTemporaryBytes());
        RgnVolumeProfileRequest.volumeRetainedBytes(output, limits.volumeRetainedBytes());
        RgnVolumeProfileRequest.volumeCells(output, limits.volumeCells());
        RgnVolumeProfileRequest.sourceBytes(output, limits.sourceBytes());
        RgnVolumeProfileRequest.sourceScratchBytes(output, limits.sourceScratchBytes());
        RgnVolumeProfileRequest.proposalsPerState(output, limits.proposalsPerState());
        return output;
    }
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.preparation;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import rgn.geometry.Vec3;
import rgn.internal.ffm.RgnDeclaredPhase;
import rgn.internal.ffm.RgnGroundInput;
import rgn.internal.ffm.RgnSampledMove;
import rgn.internal.ffm.RgnSampledStep;
import rgn.internal.transport.BindingFailures;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.movement.SampledMovement;
import rgn.movement.State;
import rgn.movement.preparation.MovementSequenceRequest;
import rgn.movement.preparation.PreparationLimits;
import rgn.movement.preparation.PreparationSettings;
import rgn.support.Revision;

/** Internal common preparation transport; owns no handle and retains no input memory. */
public final class PreparationWire {
    private PreparationWire() {}

    public static void write(MemorySegment output, MovementSequenceRequest.Phase value) {
        GeometryWire.write(RgnDeclaredPhase.terminal(output), value.endpoint());
        RgnDeclaredPhase.duration(output, value.duration());
        RgnDeclaredPhase.moveIndex(output, value.moveIndex());
    }

    public static MemorySegment input(Arena arena, MovementSequenceRequest request) {
        return input(arena, request.world(), request.request(), request.gravity(), request.start(),
            request.goal(), request.body(), request.settings(), request.limits());
    }

    public static MemorySegment input(Arena arena, Revision world, Revision request, Vec3 gravity,
        State start, State goal, long body, PreparationSettings settings,
        PreparationLimits limits) {
        var output = RgnGroundInput.allocate(arena);
        GeometryWire.write(RgnGroundInput.world(output), world);
        GeometryWire.write(RgnGroundInput.request(output), request);
        GeometryWire.write(RgnGroundInput.gravity(output), gravity);
        GeometryWire.write(RgnGroundInput.initial(output), start);
        GeometryWire.write(RgnGroundInput.terminal(output), goal);
        RgnGroundInput.body(output, body);
        RgnGroundInput.positionError(output, settings.positionError());
        RgnGroundInput.velocityError(output, settings.velocityError());
        RgnGroundInput.timeError(output, settings.timeError());
        RgnGroundInput.maximumStep(output, settings.maximumStep());
        RgnGroundInput.work(output, limits.work());
        RgnGroundInput.inputBytes(output, limits.inputBytes());
        RgnGroundInput.checkBytes(output, limits.checkBytes());
        RgnGroundInput.sequencePhases(output, limits.sequencePhases());
        RgnGroundInput.sequenceScratchBytes(output, limits.sequenceScratchBytes());
        RgnGroundInput.sequenceBytes(output, limits.sequenceBytes());
        RgnGroundInput.samplingBytes(output, limits.samplingBytes());
        RgnGroundInput.movementChoices(output, limits.movementChoices());
        return output;
    }

    public static long sampledStepCount(List<SampledMovement> sampled, long availableBytes) {
        long count = 0;
        for (var move : sampled) {
            int steps = move.steps().size();
            if (move.maximumBytes() > availableBytes) {
                throw BindingFailures.inputLimit();
            }
            availableBytes -= move.maximumBytes();
            if (steps > availableBytes / RgnSampledStep.sizeof()) {
                throw BindingFailures.inputLimit();
            }
            availableBytes -= steps * RgnSampledStep.sizeof();
            count += steps;
        }
        return count;
    }
    // S ticks and M models are copied in O(S+M) into two arena-owned buffers.
    // O(1) local state. Native ownership starts with its separately bounded copy.
    public static void writeSampled(List<SampledMovement> sampled, MemorySegment models,
        int modelCount, MemorySegment steps, long stepCount) {
        long offset = 0;
        int index = 0;
        for (var move : sampled) {
            long first = offset;
            int count = move.steps().size();
            for (var step : move.steps()) {
                MovementWire.write(RgnSampledStep.asSlice(steps, offset++), step);
            }
            MovementWire.requireSize(offset - first, count);
            MovementWire.write(RgnSampledMove.asSlice(models, index++), move, first, count);
        }
        MovementWire.requireSize(index, modelCount);
        MovementWire.requireSize(offset, stepCount);
    }
}

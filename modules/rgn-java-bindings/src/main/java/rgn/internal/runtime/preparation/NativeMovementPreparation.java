// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.preparation;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import rgn.internal.ffm.RgnDeclaredPhase;
import rgn.internal.ffm.RgnMove;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSampledEdge;
import rgn.internal.ffm.RgnSampledMove;
import rgn.internal.ffm.RgnSampledNode;
import rgn.internal.ffm.RgnSampledStep;
import rgn.internal.runtime.navigation.NativePlan;
import rgn.internal.transport.BindingFailures;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.preparation.PreparationWire;
import rgn.internal.transport.search.SampledSearchWire;
import rgn.movement.MovementValidator;
import rgn.movement.MovementWorld;
import rgn.movement.preparation.PreparedMovement;
import rgn.movement.preparation.MovementPreparation;
import rgn.movement.preparation.MovementSequenceRequest;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan;
import rgn.navigation.search.SampledSearchRequest;
import rgn.support.Status;

/** Domain-independent host sequence preparation and finite sampled graph search. */
public final class NativeMovementPreparation implements MovementPreparation {
    public NativeMovementPreparation() {}
    @Override
    public PreparedMovement.Result prepare(PreparedMovement.Request request, MovementWorld world) {
        return NativePreparedMovement.prepare(request, world);
    }

    public NavigationPlan open(SampledSearchRequest request, MovementValidator validator) {
        Objects.requireNonNull(validator);
        var nodes = request.nodes();
        var moves = request.moves();
        int nodeCount = nodes.size();
        int moveCount = moves.size();
        if (request.start() < 0 || request.start() >= nodeCount || request.goal() < 0 ||
            request.goal() >= nodeCount) {
            throw new PlanningException(new NavigationPlan.Report(Status.INVALID, 0, 0, 0, 0),
                                        null);
        }
        var limits = request.limits().sequence();
        long wireBytes = RgnSampledNode.sizeof() * nodeCount + RgnSampledMove.sizeof() * moveCount;
        if (wireBytes > limits.inputBytes() || nodeCount > request.limits().sourceStates() ||
            moveCount > limits.movementChoices()) {
            throw BindingFailures.inputLimit();
        }
        long remaining = limits.inputBytes() - wireBytes;
        long edgeCount = 0;
        for (var node : nodes) {
            long count = node.edges().size();
            if (count > remaining / RgnSampledEdge.sizeof()) {
                throw BindingFailures.inputLimit();
            }
            remaining -= count * RgnSampledEdge.sizeof();
            edgeCount += count;
        }
        long stepCount = PreparationWire.sampledStepCount(moves, remaining);
        long totalEdges = edgeCount;
        return NativePlan.open(false, (call, lifetime, callback, result, report) -> {
            var input = SampledSearchWire.input(call, request);
            var callbacks = callback.preparationHost(call, validator, lifetime);
            var nodeData = RgnSampledNode.allocateArray(nodeCount, call);
            var edgeData = RgnSampledEdge.allocateArray(totalEdges, call);
            var moveData = RgnSampledMove.allocateArray(moveCount, call);
            var stepData = RgnSampledStep.allocateArray(stepCount, call);
            SampledSearchWire.writeGraph(nodes, nodeData, nodeCount, edgeData, totalEdges);
            PreparationWire.writeSampled(moves, moveData, moveCount, stepData, stepCount);
            return RgnNative.rgnOpenSampledSearch(
                input, nodeData, nodeCount, request.start(), request.goal(), edgeData, totalEdges,
                moveData, moveCount, stepData, stepCount, callbacks, result, report);
        });
    }

    public NavigationPlan prepare(MovementSequenceRequest request, MovementValidator host) {
        var moves = request.moves();
        var sampled = request.sampledMoves();
        var phases = request.phases();
        int moveCount = moves.size();
        int sampledCount = sampled.size();
        int phaseCount = phases.size();
        var limits = request.limits();
        long wireBytes = RgnMove.sizeof() * moveCount + RgnDeclaredPhase.sizeof() * phaseCount +
                         RgnSampledMove.sizeof() * sampledCount;
        if (wireBytes > limits.inputBytes() ||
            (long)moveCount + sampledCount > limits.movementChoices() ||
            phaseCount > limits.sequencePhases()) {
            throw BindingFailures.inputLimit();
        }
        long stepCount = PreparationWire.sampledStepCount(sampled, limits.inputBytes() - wireBytes);
        return openNative(host, (call, callbacks, result, report) -> {
            var input = PreparationWire.input(call, request);
            var phaseData = RgnDeclaredPhase.allocateArray(phaseCount, call);
            int index = 0;
            for (var phase : phases) {
                PreparationWire.write(RgnDeclaredPhase.asSlice(phaseData, index++), phase);
            }
            MovementWire.requireSize(index, phaseCount);
            var encodedMoves = MovementWire.moves(call, moves, moveCount);
            if (sampledCount == 0) {
                return RgnNative.rgnPrepareGroundSequence(input, encodedMoves, moveCount, phaseData,
                                                          phaseCount, callbacks, result, report);
            }
            var sampledData = RgnSampledMove.allocateArray(sampledCount, call);
            var stepData = RgnSampledStep.allocateArray(stepCount, call);
            PreparationWire.writeSampled(sampled, sampledData, sampledCount, stepData, stepCount);
            return RgnNative.rgnPrepareGroundSequenceWithSamples(
                input, encodedMoves, moveCount, sampledData, sampledCount, stepData, stepCount,
                phaseData, phaseCount, callbacks, result, report);
        });
    }

    @FunctionalInterface
    private interface OpenPreparation {
        int open(Arena call, MemorySegment callbacks, MemorySegment handle, MemorySegment report);
    }

    private NavigationPlan openNative(MovementValidator host, OpenPreparation prepare) {
        Objects.requireNonNull(host);
        return NativePlan.open(false, (call, lifetime, callback, handle, report) -> {
            return prepare.open(call, callback.preparationHost(call, host, lifetime), handle,
                                report);
        });
    }
}

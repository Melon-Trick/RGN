// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.regional;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import rgn.internal.ffm.RgnMove;
import rgn.internal.ffm.RgnRegionalLoad;
import rgn.internal.ffm.RgnRegionalLocalEdge;
import rgn.internal.ffm.RgnRegionalLocalNode;
import rgn.internal.ffm.RgnRegionalLocalView;
import rgn.internal.ffm.RgnRegionalPlanInput;
import rgn.internal.ffm.RgnRegionalStoppedInput;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.runtime.navigation.NativeExecution;
import rgn.internal.transport.CallbackStatus;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.execution.ExecutionWire;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.internal.transport.search.SearchWire;
import rgn.navigation.regional.RegionalRefinement.Departure;
import rgn.navigation.regional.RegionalRefinement.Provider;
import rgn.navigation.regional.RegionalRefinement;
import rgn.support.Status;

public final class RegionalRefinementWire implements AutoCloseable {
    private final Provider provider;
    private final HostCallbacks callbacks;
    private Arena transfer;

    public RegionalRefinementWire(Provider provider, HostCallbacks callbacks) {
        this.provider = provider;
        this.callbacks = callbacks;
    }

    public MemorySegment stub(Arena call) {
        return RgnRegionalLoad.allocate(this::load, call);
    }

    private int load(MemorySegment user, MemorySegment region, MemorySegment output, long bytes,
        long available, MemorySegment work) {
        try {
            close();
            var requested = GeometryWire.revision(region.reinterpret(RgnRevision.sizeof()));
            var result = provider.load(requested, bytes, available);
            int status = CallbackStatus.outcome(result.status(), result.work(), available, work);
            if (status != NativeStatus.encode(Status.READY)) {
                return status;
            }
            var value = result.region();
            if (!requested.equals(value.revision())) {
                return NativeStatus.encode(Status.STALE);
            }
            int nodeCount = value.nodes().size();
            int edgeCount = value.edges().size();
            long nodeBytes = nodeCount * RgnRegionalLocalNode.sizeof();
            if (nodeBytes > bytes
                || edgeCount > (bytes - nodeBytes) / RgnRegionalLocalEdge.sizeof()) {
                return NativeStatus.encode(Status.MEMORY_LIMIT);
            }
            long encodeWork = (long) nodeCount + edgeCount;
            if (encodeWork > available - result.work()) {
                return NativeStatus.encode(Status.WORK_LIMIT);
            }
            CallbackStatus.outcome(Status.READY, result.work() + encodeWork, available, work);
            // O(N+E) wire payload for one region. Its arena is released before
            // the next host call, after native conversion into the window.
            transfer = Arena.ofConfined();
            var nodes = nodeCount == 0 ? MemorySegment.NULL
                                       : RgnRegionalLocalNode.allocateArray(nodeCount, transfer);
            var edges = edgeCount == 0 ? MemorySegment.NULL
                                       : RgnRegionalLocalEdge.allocateArray(edgeCount, transfer);
            int index = 0;
            for (var node : value.nodes()) {
                var item = RgnRegionalLocalNode.asSlice(nodes, index++);
                GeometryWire.write(RgnRegionalLocalNode.state(item), node.state());
                RgnRegionalLocalNode.firstEdge(item, node.firstEdge());
                RgnRegionalLocalNode.edgeCount(item, node.edgeCount());
            }
            MovementWire.requireSize(index, nodeCount);
            index = 0;
            for (var edge : value.edges()) {
                var item = RgnRegionalLocalEdge.asSlice(edges, index++);
                RgnRegionalLocalEdge.target(item, edge.target());
                MovementWire.write(RgnRegionalLocalEdge.movement(item), edge.movement());
            }
            MovementWire.requireSize(index, edgeCount);
            var wire = output.reinterpret(RgnRegionalLocalView.sizeof());
            GeometryWire.write(RgnRegionalLocalView.region(wire), value.revision());
            GeometryWire.write(RgnRegionalLocalView.bounds(wire), value.bounds());
            RgnRegionalLocalView.nodes(wire, nodes);
            RgnRegionalLocalView.edges(wire, edges);
            RgnRegionalLocalView.nodeCount(wire, nodeCount);
            RgnRegionalLocalView.edgeCount(wire, edgeCount);
            RgnRegionalLocalView.complete(wire, value.complete() ? 1 : 0);
            return status;
        } catch (Throwable error) {
            return callbacks.failed(error);
        }
    }

    public static MemorySegment input(Arena call, RegionalRefinement input) {
        var wire = RgnRegionalPlanInput.allocate(call);
        GeometryWire.write(RgnRegionalPlanInput.world(wire), input.world());
        GeometryWire.write(RgnRegionalPlanInput.window(wire), input.window());
        GeometryWire.write(RgnRegionalPlanInput.gravity(wire), input.gravity());
        var settings = input.settings();
        RgnRegionalPlanInput.strategy(wire, SearchWire.strategy(settings.strategy()));
        RgnRegionalPlanInput.positionError(wire, settings.positionError());
        RgnRegionalPlanInput.velocityError(wire, settings.velocityError());
        RgnRegionalPlanInput.timeError(wire, settings.timeError());
        RgnRegionalPlanInput.maximumStep(wire, settings.maximumStep());
        var limits = input.limits();
        RgnRegionalPlanInput.work(wire, limits.work());
        RgnRegionalPlanInput.maximumLookupBytes(wire, limits.maximumLookupBytes());
        RgnRegionalPlanInput.maximumTransferBytes(wire, limits.maximumTransferBytes());
        RgnRegionalPlanInput.maximumLoadBytes(wire, limits.maximumLoadBytes());
        RgnRegionalPlanInput.searchStates(wire, limits.searchStates());
        RgnRegionalPlanInput.queueEntries(wire, limits.queueEntries());
        RgnRegionalPlanInput.searchBytes(wire, limits.searchBytes());
        RgnRegionalPlanInput.pathBytes(wire, limits.pathBytes());
        RgnRegionalPlanInput.checkBytes(wire, limits.checkBytes());
        RgnRegionalPlanInput.sequencePhases(wire, limits.sequencePhases());
        RgnRegionalPlanInput.sequenceScratchBytes(wire, limits.sequenceScratchBytes());
        RgnRegionalPlanInput.sequenceBytes(wire, limits.sequenceBytes());
        RgnRegionalPlanInput.samplingBytes(wire, limits.samplingBytes());
        return wire;
    }

    public static MemorySegment departure(Arena call, Departure input) {
        var wire = RgnRegionalStoppedInput.allocate(call);
        RgnRegionalStoppedInput.previous(wire, NativeExecution.planHandle(input.previous()));
        ExecutionWire.write(RgnRegionalStoppedInput.observation(wire), input.observation());
        input.connector().ifPresent(value -> {
            var move = RgnMove.allocate(call);
            MovementWire.write(move, value);
            RgnRegionalStoppedInput.connector(wire, move);
        });
        return wire;
    }

    @Override
    public void close() {
        if (transfer != null) {
            transfer.close();
            transfer = null;
        }
    }
}

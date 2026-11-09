// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.search;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import rgn.internal.ffm.RgnGroundInput;
import rgn.internal.ffm.RgnSampledEdge;
import rgn.internal.ffm.RgnSampledNode;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.preparation.PreparationWire;
import rgn.navigation.search.SampledSearchRequest;

/** Internal finite host graph transport; the native plan owns its bounded copy. */
public final class SampledSearchWire {
    private SampledSearchWire() {}

    public static MemorySegment input(Arena arena, SampledSearchRequest request) {
        var limits = request.limits();
        var output = PreparationWire.input(arena, request.world(), request.request(),
            request.gravity(), request.nodes().get(request.start()).state(),
            request.nodes().get(request.goal()).state(), request.body(), request.settings(),
            limits.sequence());
        RgnGroundInput.strategy(output, SearchWire.strategy(request.strategy()));
        RgnGroundInput.sourceStates(output, limits.sourceStates());
        RgnGroundInput.sourceBytes(output, limits.sourceBytes());
        RgnGroundInput.searchStates(output, limits.searchStates());
        RgnGroundInput.queueEntries(output, limits.queueEntries());
        RgnGroundInput.searchBytes(output, limits.searchBytes());
        RgnGroundInput.pathBytes(output, limits.pathBytes());
        return output;
    }
    // O(V+E) to write contiguous node ranges and edges, with O(1) scratch,
    // excluding the arena-owned buffers and the bounded native graph copy.
    public static void writeGraph(List<SampledSearchRequest.Node> nodes, MemorySegment nodeData,
        int nodeCount, MemorySegment edgeData, long edgeCount) {
        int index = 0;
        long offset = 0;
        for (var node : nodes) {
            var encoded = RgnSampledNode.asSlice(nodeData, index++);
            GeometryWire.write(RgnSampledNode.state(encoded), node.state());
            long first = offset;
            for (var edge : node.edges()) {
                var encodedEdge = RgnSampledEdge.asSlice(edgeData, offset++);
                RgnSampledEdge.target(encodedEdge, edge.target());
                RgnSampledEdge.moveIndex(encodedEdge, edge.moveIndex());
            }
            RgnSampledNode.firstEdge(encoded, first);
            RgnSampledNode.edgeCount(encoded, offset - first);
        }
        MovementWire.requireSize(index, nodeCount);
        MovementWire.requireSize(offset, edgeCount);
    }
}

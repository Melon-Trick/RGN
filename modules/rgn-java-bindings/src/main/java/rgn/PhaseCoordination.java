// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import rgn.GroundExecution.ExecutionException;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Revision;
import rgn.internal.ffm.RgnPhasePermitInput;
import rgn.internal.ffm.RgnPhasePermitPeer;

/** A host-issued permit for one phase and the applied programs of its ordered peers. */
public final class PhaseCoordination {
    private PhaseCoordination() {}

    /** Names a peer by the applied receipt and its index in the borrowed population. */
    public record Peer(GroundExecution owner, Revision execution, long actorIndex, long body,
                       long observationVersion, long receiptSequence, double trackingError) {}

    public record Limits(long work, long maximumBytes, long maximumWireBytes) {
        public Limits {
            if (work < 0 || maximumBytes < 0 || maximumWireBytes < 0) {
                throw new IllegalArgumentException("Phase permit quotas must be nonnegative");
            }
        }
    }

    /** Peer order is increasing by actor index. The list is borrowed for the proposal only. */
    public record Permit(Revision revision, Revision population, Revision frame, long body,
                         long observationVersion, double sampledAt, double duration, List<Peer> peers,
                         Limits limits) {}

    static MemorySegment write(Arena call, Permit permit) {
        int count = permit.peers().size();
        var limits = permit.limits();
        long bytes = RgnPhasePermitInput.sizeof() + RgnPhasePermitPeer.sizeof() * count;
        if (count == 0) {
            throw new ExecutionException(Status.INVALID, null);
        }
        if (bytes > limits.maximumWireBytes()) {
            throw new ExecutionException(Status.MEMORY_LIMIT, null);
        }
        if (count > limits.work()) {
            throw new ExecutionException(Status.WORK_LIMIT, null);
        }
        // For P peers the wire uses O(P) time and temporary bytes. Native
        // conversion and each execution's preparation have separate caps.
        var peers = RgnPhasePermitPeer.allocateArray(count, call);
        int index = 0;
        for (var peer : permit.peers()) {
            if (index == count || peer.actorIndex() < 0) {
                throw new ExecutionException(Status.INVALID, null);
            }
            var output = RgnPhasePermitPeer.asSlice(peers, index++);
            RgnPhasePermitPeer.owner(output, peer.owner().planHandle());
            GroundWire.write(RgnPhasePermitPeer.execution(output), peer.execution());
            RgnPhasePermitPeer.actorIndex(output, peer.actorIndex());
            RgnPhasePermitPeer.body(output, peer.body());
            RgnPhasePermitPeer.observationVersion(output, peer.observationVersion());
            RgnPhasePermitPeer.receiptSequence(output, peer.receiptSequence());
            RgnPhasePermitPeer.trackingError(output, peer.trackingError());
        }
        if (index != count) {
            throw new ExecutionException(Status.INVALID, null);
        }
        var output = RgnPhasePermitInput.allocate(call);
        writeMetadata(output, permit);
        RgnPhasePermitInput.peers(output, peers);
        RgnPhasePermitInput.peerCount(output, count);
        RgnPhasePermitInput.work(output, limits.work());
        RgnPhasePermitInput.maximumBytes(output, limits.maximumBytes());
        return output;
    }

    static void writeMetadata(MemorySegment output, Permit permit) {
        GroundWire.write(RgnPhasePermitInput.revision(output), permit.revision());
        GroundWire.write(RgnPhasePermitInput.population(output), permit.population());
        GroundWire.write(RgnPhasePermitInput.frame(output), permit.frame());
        RgnPhasePermitInput.body(output, permit.body());
        RgnPhasePermitInput.observationVersion(output, permit.observationVersion());
        RgnPhasePermitInput.sampledAt(output, permit.sampledAt());
        RgnPhasePermitInput.duration(output, permit.duration());
    }
}

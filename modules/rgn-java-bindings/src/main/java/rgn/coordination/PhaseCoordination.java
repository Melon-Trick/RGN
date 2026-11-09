// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.coordination;

import java.util.List;
import rgn.navigation.execution.MovementExecution;
import rgn.support.Revision;

/** A host-issued permit for one phase and the applied programs of its ordered peers. */
public final class PhaseCoordination {
    private PhaseCoordination() {}

    /** Names a peer by the applied receipt and its index in the borrowed population. */
    public record Peer(MovementExecution owner, Revision execution, long actorIndex, long body,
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
}

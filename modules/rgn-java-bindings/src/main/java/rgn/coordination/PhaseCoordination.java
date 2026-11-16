// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.coordination;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.motion.avoidance.Contingency;
import rgn.navigation.execution.MovementExecution;
import rgn.support.Revision;

/** A host-issued permit for one phase and the applied programs of its ordered peers. */
public final class PhaseCoordination {
    private PhaseCoordination() {}

    /** The permit names the authorized revision independently of the offered bounds. */
    public record Alternative(Revision revision, Contingency value) {
        public Alternative {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(value);
        }
    }

    /** Names a peer by the applied receipt and its index in the borrowed population. */
    public record Peer(MovementExecution owner, Revision execution, long actorIndex, long body,
                       long observationVersion, long receiptSequence, double trackingError,
                       Optional<Alternative> alternative) {
        public Peer { Objects.requireNonNull(alternative); }
        public Peer(MovementExecution owner, Revision execution, long actorIndex, long body,
                    long observationVersion, long receiptSequence, double trackingError) {
            this(owner, execution, actorIndex, body, observationVersion, receiptSequence,
                 trackingError, Optional.empty());
        }
    }

    /** Maximum branches across all peers. The callback cap applies per query under the execution grant. */
    public record Limits(long work, long maximumBytes, long maximumWireBytes, long maximumBranches,
                         long maximumCallbackBytes) {
        public Limits {
            if (work < 0 || maximumBytes < 0 || maximumWireBytes < 0 || maximumBranches < 0 ||
                maximumCallbackBytes < 0) {
                throw new IllegalArgumentException("Phase permit quotas must be nonnegative");
            }
        }
        public Limits(long work, long maximumBytes, long maximumWireBytes) {
            this(work, maximumBytes, maximumWireBytes, 0, 0);
        }
    }

    /** Peer order is increasing by actor index. The list is borrowed for the proposal only. */
    public record Permit(Revision revision, Revision population, Revision frame, long body,
        long observationVersion, double sampledAt, double duration, List<Peer> peers,
        Limits limits) {}
}

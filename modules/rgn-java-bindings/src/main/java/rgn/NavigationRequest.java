// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.Objects;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.GroundRequest.Revision;

/** Immutable, owner-authorized request overrides. Absence inherits; zero is explicit. */
public record NavigationRequest(Revision revision, Optional<Revision> repairRevision,
                                Optional<Search> search, OptionalLong pathBytes) {
    public NavigationRequest {
        Objects.requireNonNull(revision);
        Objects.requireNonNull(repairRevision);
        Objects.requireNonNull(search);
        Objects.requireNonNull(pathBytes);
        if (pathBytes.isPresent() && pathBytes.getAsLong() < 0) {
            throw new IllegalArgumentException("Path bytes must be nonnegative");
        }
    }
    /** Granted by the root profile's owner; requests cannot grant permissions. */
    public record Policy(boolean search, boolean path) {}
    /** Whole-section replacement of search capacities. */
    public record Search(long states, long queueEntries, long bytes) {
        public Search {
            if (states < 0 || queueEntries < 0 || bytes < 0) {
                throw new IllegalArgumentException("Search limits must be nonnegative");
            }
        }
    }
    /** One cumulative setup budget, including both snapshots when repair is enabled.
     * Movement and following payloads are shared, with no new table allocation.
     * Native navigation values/keys and control allocations remain separate. */
    public record Limits(long work, long strategyKeyBytes, long movements, long movementKeyBytes,
                         long durations, long followingCandidates) {
        public Limits {
            if (work < 0 || strategyKeyBytes < 0 || movements < 0 || movementKeyBytes < 0 ||
                durations < 0 || followingCandidates < 0) {
                throw new IllegalArgumentException("Resolution limits must be nonnegative");
            }
        }
    }
    public enum Origin { COMMON, PROFILE, REQUEST }
    /** Native resolved values and provenance, independent of the handle's lifetime. */
    public record Configuration(Revision effective, Revision common, Optional<Revision> profile,
                                Optional<Revision> request, Origin searchOrigin, Origin pathOrigin,
                                Search search, long pathBytes, long sharedEntries,
                                boolean sharedMovementTable, boolean sharedFollowingTable) {}
    /** Sharing flags concern immutable payloads, not total process memory. */
    public record Report(long work, Configuration configuration, Optional<Configuration> repair) {}
}

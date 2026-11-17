// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.context;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.movement.State;
import rgn.navigation.NavigationPlan;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.search.SearchQuery;
import rgn.support.Revision;

/** Read-only classification with one owner-thread selection on the ranked topology. */
public interface DestinationRanking extends AutoCloseable {
    /** State is in the selected domain's frame. IDs are distinct unsigned 64-bit tokens. */
    record Candidate(long id, Domain domain, State state, boolean allowed, double terminalCost) {
        public Candidate {
            Objects.requireNonNull(domain);
            Objects.requireNonNull(state);
        }
    }

    enum Eligibility { REACHABLE, EXCLUDED, ABSENT, UNREACHABLE }
    record Costs(double route, double total) {}
    /** Costs are supplied only for reachable candidates. Terminal cost uses the profile's objective. */
    record Entry(long id, Eligibility eligibility, double terminalCost, Optional<Costs> costs) {}
    /** Native PMR counts include conversion and source storage. JVM and fixed controls are separate. */
    record Report(Revision graph, Revision world, long work, long residentBytes, long peakBytes,
                  SearchQuery.Statistics traversal) {}

    /** Captured facts, still readable after selecting a plan or closing. */
    List<Entry> entries();
    Report report();
    /** Uses the original work grant. Successful selection transfers the plan independently. */
    NavigationPlan open(long candidateId, Revision revision);
    @Override void close();
}

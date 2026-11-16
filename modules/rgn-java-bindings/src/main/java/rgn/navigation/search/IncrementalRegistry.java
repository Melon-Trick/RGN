// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.search;

import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.navigation.search.BoundIncrementalRegistry;

/** Owner-thread registry, retaining callback stubs until native retirement succeeds. */
public interface IncrementalRegistry extends AutoCloseable {
    record Build(SearchRegistry.Report report, Optional<IncrementalRegistry> registry) {}
    static Build create(SearchRegistry.Limits limits, SearchRegistry.DelegationLimits delegation) {
        return BoundIncrementalRegistry.create(Objects.requireNonNull(limits),
                                               Objects.requireNonNull(delegation));
    }
    SearchRegistry.Report add(String key, IncrementalAlgorithm.Capabilities capabilities,
                              IncrementalAlgorithm algorithm);
    SearchRegistry.Report inspect();
    Optional<Throwable> retirementFailure();
    IncrementalQuery.Build open(RevisableSearchGraph graph, IncrementalQuery.Open input);
    /** Refusal preserves the owner/stubs, throwing SearchException. */
    @Override void close();
}

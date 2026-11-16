// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.search;

import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.navigation.search.BoundSearchRegistry;
import rgn.support.Status;

/** Thread-confined native registry with owned stubs and bounded Java query-state slots. */
public interface SearchRegistry extends AutoCloseable {
    /** Native custom entries/key bytes/setup work; Java wire/visited callback bytes and
     * live VM slots are separate. Integrated queries do not use Java state slots.
     * No limit claims a total heap/RSS bound; host allocations/work remain explicit. */
    record Limits(long maximumStrategies, long maximumKeyBytes, long work, long maximumWireBytes,
                  long maximumCallbackBytes, int maximumLiveQueries) {
        public Limits {
            if (maximumStrategies < 0 || maximumStrategies > Integer.MAX_VALUE ||
                maximumKeyBytes < 0 || work < 0 || maximumWireBytes < 0 ||
                maximumCallbackBytes < 0 || maximumLiveQueries < 0)
                throw new IllegalArgumentException("Invalid search registry limits");
        }
    }
    record Report(Status status, long strategies, long keyBytes, long work, long handleBytes,
                  long nativeRetirementFailures, int liveJavaQueries, long javaRetirementFailures,
                  Optional<Throwable> retirementFailure, long wireBytes) {}
    record Build(Report report, Optional<SearchRegistry> registry) {}
    /** Aggregate native child creations/depth and bytes per strategy key, distinct
     * from VM slots and the parent's shared search bytes/work. */
    record DelegationLimits(long maximumQueries, long maximumDepth, long maximumKeyBytes) {
        public DelegationLimits {
            if (maximumQueries < 0 || maximumDepth < 0 || maximumKeyBytes < 0)
                throw new IllegalArgumentException("Negative delegation limit");
        }
    }
    static Build create(Limits limits) {
        return BoundSearchRegistry.create(Objects.requireNonNull(limits));
    }
    static Build create(Limits limits, DelegationLimits delegation) {
        return BoundSearchRegistry.create(Objects.requireNonNull(limits),
                                          Objects.requireNonNull(delegation));
    }
    Report add(String key, SearchAlgorithm algorithm);
    Report inspect();
    /** First VM retirement cause, inspectable even after successful close. */
    Optional<Throwable> retirementFailure();
    /** Uses the same SearchQuery owner, source, output and original grant as integrated open. */
    SearchQuery.Build open(SearchSpace source, SearchQuery.Request request);
    /** Refusal throws SearchException and keeps the registry/stubs live. */
    @Override void close();
}

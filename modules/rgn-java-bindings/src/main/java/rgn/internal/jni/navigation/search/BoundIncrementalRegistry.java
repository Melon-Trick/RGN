// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.search;

import java.util.Objects;
import rgn.navigation.search.IncrementalAlgorithm;
import rgn.navigation.search.IncrementalQuery;
import rgn.navigation.search.IncrementalRegistry;
import rgn.navigation.search.RevisableSearchGraph;
import rgn.navigation.search.SearchRegistry;

/** Repair-family interface using the same registry and retirement mechanisms. */
public final class BoundIncrementalRegistry extends BoundRegistry implements IncrementalRegistry {
    private BoundIncrementalRegistry(NativeRegistries peer) { super(peer); }
    public static Build create(SearchRegistry.Limits limits,
                               SearchRegistry.DelegationLimits delegation) {
        var built = createRoot(limits, delegation);
        boolean transferred = false;
        try {
            var registry = built.registries().map(
                value -> (IncrementalRegistry) new BoundIncrementalRegistry(value));
            var result = new Build(creation(built), registry);
            transferred = true;
            return result;
        } finally {
            if (!transferred)
                built.registries().ifPresent(NativeRegistries::close);
        }
    }
    @Override
    public SearchRegistry.Report add(String key, IncrementalAlgorithm.Capabilities capabilities,
                                     IncrementalAlgorithm algorithm) {
        Objects.requireNonNull(key);
        Objects.requireNonNull(capabilities);
        Objects.requireNonNull(algorithm);
        return report(nativeValue().addIncremental(key, algorithm, capabilities));
    }
    @Override
    public IncrementalQuery.Build open(RevisableSearchGraph graph, IncrementalQuery.Open input) {
        return BoundIncrementalQuery.open(nativeValue(), Objects.requireNonNull(graph),
                                          Objects.requireNonNull(input));
    }
}

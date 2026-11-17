// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.search;

import java.util.Objects;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.SearchSpace;

/** Static-family interface over one actual native registry. */
public final class BoundSearchRegistry extends BoundRegistry implements SearchRegistry {
    private BoundSearchRegistry(NativeRegistries peer) { super(peer); }
    public static NativeRegistries nativeValue(SearchRegistry registry) {
        if (!(registry instanceof BoundSearchRegistry bound))
            throw new IllegalArgumentException("An RGN JNI search registry is required");
        return bound.nativeValue();
    }
    public static Build create(Limits limits) {
        // No child delegation capability is granted by the overload without limits.
        return create(limits, new DelegationLimits(0, 0, 0));
    }
    public static Build create(Limits limits, DelegationLimits delegation) {
        var built = createRoot(limits, delegation);
        boolean transferred = false;
        try {
            var registry =
                built.registries().map(value -> (SearchRegistry) new BoundSearchRegistry(value));
            var result = new Build(creation(built), registry);
            transferred = true;
            return result;
        } finally {
            if (!transferred)
                built.registries().ifPresent(NativeRegistries::close);
        }
    }
    @Override
    public Report add(String key, SearchAlgorithm algorithm) {
        Objects.requireNonNull(key);
        Objects.requireNonNull(algorithm);
        return report(nativeValue().add(key, algorithm));
    }
    @Override
    public SearchQuery.Build open(SearchSpace source, SearchQuery.Request request) {
        return BoundSearchQuery.open(nativeValue(), Objects.requireNonNull(source),
                                     Objects.requireNonNull(request));
    }
}

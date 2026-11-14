// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.navigation;

import java.util.Objects;
import rgn.motion.smoothing.PlanSmoothing.Strategy;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchStrategy;

/** Immutable deferred selection shared by native backends; no layout, encoder or registry. */
public final class AlgorithmKey {
    private final String literal;
    private final Enum<?> builtin;
    private AlgorithmKey(String literal, Enum<?> builtin) {
        this.literal = literal;
        this.builtin = builtin;
    }
    public static AlgorithmKey of(String key) {
        return new AlgorithmKey(Objects.requireNonNull(key), null);
    }
    public static AlgorithmKey of(SearchStrategy key) {
        return new AlgorithmKey(null, Objects.requireNonNull(key));
    }
    public static AlgorithmKey of(IncrementalStrategy key) {
        return new AlgorithmKey(null, Objects.requireNonNull(key));
    }
    public static AlgorithmKey of(Strategy key) {
        return new AlgorithmKey(null, Objects.requireNonNull(key));
    }
    public String literal() { return literal; }
    public Enum<?> builtin() { return builtin; }
    /** O(1) lower bound before any backend computes an encoded literal size. */
    public long minimumRetainedBytes() { return literal == null ? 0 : literal.length(); }
}

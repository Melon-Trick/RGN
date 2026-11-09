// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.search;

import java.lang.foreign.MemorySegment;
import java.util.Objects;
import rgn.internal.ffm.RgnNative;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.smoothing.SmoothingWire;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.smoothing.PlanSmoothing.Strategy;
import rgn.motion.steering.Steering.Issue;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Status;

/** Deferred built-in catalogue lookup or immutable literal. No Java key catalogue. */
public final class NavigationAlgorithmKey {
    private final String literal;
    private final Enum<?> builtin;
    private NavigationAlgorithmKey(String literal, Enum<?> builtin) {
        this.literal = literal;
        this.builtin = builtin;
    }
    public static NavigationAlgorithmKey of(String key) {
        return new NavigationAlgorithmKey(Objects.requireNonNull(key), null);
    }
    public static NavigationAlgorithmKey of(SearchStrategy key) {
        return new NavigationAlgorithmKey(null, Objects.requireNonNull(key));
    }
    public static NavigationAlgorithmKey of(IncrementalStrategy key) {
        return new NavigationAlgorithmKey(null, Objects.requireNonNull(key));
    }
    public static NavigationAlgorithmKey of(Strategy key) {
        return new NavigationAlgorithmKey(null, Objects.requireNonNull(key));
    }
    /** Built-ins retain an enum, with no new key characters in Java setup. */
    public long retainedBytes() {
        return literal == null ? 0 : SteeringWire.keyBytes(literal, Long.MAX_VALUE);
    }
    public long minimumRetainedBytes() {
        return literal == null ? 0 : literal.length();
    }
    public void write(MemorySegment output, SteeringWire wire) {
        if (literal != null) {
            wire.writeProfileKey(output, literal);
            return;
        }
        int family, id;
        if (builtin instanceof SearchStrategy value) {
            family = RgnNative.rgnAlgorithmSearch();
            id = SearchWire.strategy(value);
        } else if (builtin instanceof IncrementalStrategy value) {
            family = RgnNative.rgnAlgorithmIncremental();
            id = SearchWire.strategy(value);
        } else {
            family = RgnNative.rgnAlgorithmSmoothing();
            id = SmoothingWire.strategy((Strategy) builtin);
        }
        var status = NativeStatus.decode(RgnNative.rgnNavigationBuiltinKey(family, id, output));
        if (status != Status.READY)
            throw new SteeringWire.Failure(status, Issue.NONE);
    }
}

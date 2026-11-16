// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.search;

import java.lang.foreign.MemorySegment;
import rgn.internal.navigation.AlgorithmKey;
import rgn.internal.ffm.RgnNative;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.smoothing.PlanSmoothing.Strategy;
import rgn.motion.steering.Steering.Issue;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Status;

/** Legacy format writer only. Shared selections carry no transport or native address. */
public final class AlgorithmKeyWire {
    private AlgorithmKeyWire() {}
    public static long retainedBytes(AlgorithmKey value) {
        return value.literal() == null ? 0 : SteeringWire.keyBytes(value.literal(), Long.MAX_VALUE);
    }
    public static void write(AlgorithmKey selection, MemorySegment output, SteeringWire wire) {
        var literal = selection.literal();
        var builtin = selection.builtin();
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
            id = switch ((Strategy)builtin) {
                case GREEDY_SHORTCUT -> RgnNative.rgnSmoothGreedyShortcut();
                case CATMULL_ROM -> RgnNative.rgnSmoothCatmullRom();
                case GRADIENT_DESCENT -> RgnNative.rgnSmoothGradientDescent();
                case HOST -> RgnNative.rgnSmoothHost();
                case NATURAL_CUBIC -> RgnNative.rgnSmoothNaturalCubic();
            };
        }
        var status = NativeStatus.decode(RgnNative.rgnNavigationBuiltinKey(family, id, output));
        if (status != Status.READY)
            throw new SteeringWire.Failure(status, Issue.NONE);
    }
}

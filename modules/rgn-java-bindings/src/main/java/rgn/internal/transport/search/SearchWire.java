// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.search;

import rgn.internal.ffm.RgnNative;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchStrategy;

/** Explicit closed ABI choices, independent of Java enum ordinals. */
public final class SearchWire {
    private SearchWire() {}

    public static int strategy(SearchStrategy value) {
        return switch (value) {
            case A_STAR -> RgnNative.rgnAStar();
            case DIJKSTRA -> RgnNative.rgnDijkstra();
        };
    }

    public static int strategy(IncrementalStrategy value) {
        return switch (value) {
            case LPA_STAR -> RgnNative.rgnLpaStar();
            case D_STAR_LITE -> RgnNative.rgnDStarLite();
            case D_STAR -> RgnNative.rgnDStar();
        };
    }
}

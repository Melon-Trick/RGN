// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.avoidance;

import java.util.Objects;
import rgn.internal.jni.support.NativeCallback;
import rgn.motion.avoidance.NeighborIndex;
import rgn.motion.avoidance.NeighborSnapshot.Query;

public final class NativeNeighborIndexCallbacks extends NativeCallback {
    private NativeNeighborIndexCallbacks() {}

    private static NeighborIndex.Reply query(NeighborIndex index, Query query, int capacity,
                                             long availableWork) {
        return Objects.requireNonNull(index.query(query, capacity, availableWork));
    }
}

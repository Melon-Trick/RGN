// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.avoidance;

import java.util.Objects;
import rgn.motion.avoidance.Contingency;
import rgn.internal.jni.support.NativeCallback;
import rgn.internal.jni.support.NativeQueryContext;

/** Typed synchronous dispatch; the native caller owns all work and scratch. */
public final class NativeContingencyCallbacks extends NativeCallback {
    private NativeContingencyCallbacks() {}
    private static Contingency.Result bounds(Contingency.Source source, double begin, double end,
                                             long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(source.bounds(begin, end, context));
        }
    }
}

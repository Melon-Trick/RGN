// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.steering;
import java.util.Objects;
import rgn.internal.jni.support.NativeCallback;
import rgn.internal.jni.support.NativeQueryContext;

/** Typed acquisition only; no selection, recipe reconstruction, physics or effect. */
public final class NativeInputCallbacks extends NativeCallback {
    private NativeInputCallbacks() {}
    private static NativeInputs.Response acquire(NativeInputs.Source source,
                                                 NativeInputs.Query query, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(source.acquire(query, context));
        }
    }
}

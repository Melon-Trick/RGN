// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.context;

import java.util.Objects;
import rgn.internal.jni.support.NativeCallback;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.navigation.ground.GroundSampling;

/** Acquisition only; the returned policy gets its own actual C++ sampler adapter. */
public final class NativeCompositionCallbacks extends NativeCallback {
    private NativeCompositionCallbacks() {}
    private static GroundSampling.Acquisition acquire(GroundSampling.Provider provider, long body,
                                                      long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(provider.acquire(body, context));
        }
    }
}

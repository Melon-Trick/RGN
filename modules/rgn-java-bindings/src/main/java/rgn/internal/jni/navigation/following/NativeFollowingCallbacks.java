// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.following;

import java.util.Objects;
import rgn.internal.jni.support.NativeCallback;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.support.Revision;

/** Synchronous observation dispatch. Selection, binding and physics remain native. */
public final class NativeFollowingCallbacks extends NativeCallback {
    private NativeFollowingCallbacks() {}
    private static Revision frame(NativeFollowing.Source source) {
        return Objects.requireNonNull(source.frame());
    }
    private static NativeFollowing.Response acquire(NativeFollowing.Source source,
                                                    NativeFollowing.Query query, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(source.acquire(query, context));
        }
    }
}

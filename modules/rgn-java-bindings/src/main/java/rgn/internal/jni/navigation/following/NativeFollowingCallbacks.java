// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.following;

import java.util.Objects;
import rgn.internal.jni.support.NativeCallback;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.internal.jni.motion.steering.NativeChoiceCallbacks;
import rgn.motion.following.PathFollowing;
import rgn.support.Revision;

/** Synchronous observation dispatch. Selection, binding and physics remain native. */
public final class NativeFollowingCallbacks extends NativeCallback {
    private NativeFollowingCallbacks() {}
    private static Revision frame(NativeFollowing.Source source) {
        return Objects.requireNonNull(source.frame());
    }
    private static Revision publicFrame(PathFollowing.ProgramSource source) {
        return Objects.requireNonNull(source.callbacks().frame());
    }
    private static PathFollowing.ProgramObservation
    publicAcquire(PathFollowing.ProgramSource source, NativeFollowing.Query query, long token) {
        try (var context = NativeQueryContext.open(token)) {
            try {
                return Objects.requireNonNull(source.callbacks().acquire(
                    new PathFollowing.ProgramQuery(query.observed(), query.epoch(), query.guide(),
                                                   query.duration(), query.phase()),
                    NativeChoiceCallbacks.acquisition(context, query.branch())));
            } catch (NativeChoiceCallbacks.RecipeRefusal refused) {
                // The shared native RecipeView retains the exact quota refusal.
                // No observation or body/revision metadata is invented on failure.
                return null;
            }
        }
    }
    private static NativeFollowing.Response acquire(NativeFollowing.Source source,
                                                    NativeFollowing.Query query, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(source.acquire(query, context));
        }
    }
}

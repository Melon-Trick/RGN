// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.execution;

import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.execution.NavigationStop;
import rgn.support.Status;

/** Public sealed stop over its existing native snapshot; no plan/world/grant retained. */
public final class BoundStop implements NavigationStop {
    private final NativeStop value;
    private final Info info;
    private BoundStop(NativeStop value, NativeStop.Info facts) {
        this.value = value;
        info = new Info(facts.observation(), facts.execution(), facts.handleBytes(), 0,
                        facts.originalGoal());
    }
    private static void reentrant() {
        if (NativeRawQuery.ownerCallActive())
            throw new ExecutionException(Status.REENTRANT, null);
    }
    public static Optional<NavigationStop> capture(NativeExecution.Owner source, Limits limits) {
        return capture(source, limits, false);
    }
    static Optional<NavigationStop> capture(NativeExecution.Owner source, Limits limits,
                                            boolean partial) {
        Objects.requireNonNull(source);
        Objects.requireNonNull(limits);
        reentrant();
        return fromBuild(source.stopped(limits.maximumNativeBytes(), partial));
    }
    public static Optional<NavigationStop> fromBuild(NativeStop.Build built) {
        var value = built.stop().orElse(null);
        boolean published = false;
        try {
            if (built.status() == Status.ABSENT) {
                if (value != null)
                    throw new LinkageError("Unexpected native proof for absent stop");
                return Optional.empty();
            }
            if (built.status() != Status.READY)
                throw new ExecutionException(built.status(), null);
            if (value == null)
                throw new LinkageError("Missing native stop proof");
            // O(1) fixed copied facts; no model/world/grant or authority is retained.
            // Native capture and VM/allocator metadata remain separate costs.
            var result = Optional.<NavigationStop>of(new BoundStop(value, value.inspect()));
            published = true;
            return result;
        } finally {
            if (!published && value != null)
                value.close();
        }
    }
    /** Borrow the actual sealed facts, never a proof reconstructed from Info. */
    public static NativeStop nativeProof(NavigationStop proof) {
        var bound = requiredProof(proof);
        reentrant();
        bound.value.checkOpen();
        return bound.value;
    }
    /** A synchronous JNI callback may return a previously sealed proof for capture. */
    public static NativeStop borrowProof(NavigationStop proof) {
        var bound = requiredProof(proof);
        bound.value.checkOpen();
        return bound.value;
    }
    private static BoundStop requiredProof(NavigationStop proof) {
        if (!(Objects.requireNonNull(proof) instanceof BoundStop bound))
            throw new IllegalArgumentException("An RGN JNI stop proof is required");
        return bound;
    }
    @Override
    public Info info() {
        return info;
    }
    @Override
    public void close() {
        reentrant();
        value.close();
    }
}

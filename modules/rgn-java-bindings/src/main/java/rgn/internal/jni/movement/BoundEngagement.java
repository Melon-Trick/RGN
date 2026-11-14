// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.movement;

import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.navigation.execution.NativeExecution;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.movement.MovementEngagement;
import rgn.support.Status;

/** Public snapshot over one existing native peer, never another execution owner. */
public final class BoundEngagement implements MovementEngagement {
    private final NativeEngagement value;
    private final Info info;
    private BoundEngagement(NativeEngagement value, NativeEngagement.Info facts) {
        this.value = value;
        // JNI has no retained C wire slots. Native control is measured by the
        // real peer; JVM objects, shared model and allocator metadata are separate.
        info = new Info(facts.observation(), facts.receiptSequence(), facts.remaining(),
                        facts.handleBytes(), 0);
    }
    private static void reentrant() {
        if (NativeRawQuery.ownerCallActive())
            throw new EngagementException(Status.REENTRANT, null);
    }
    public static Optional<MovementEngagement> capture(NativeExecution.Owner source,
                                                       Limits limits) {
        Objects.requireNonNull(source);
        Objects.requireNonNull(limits);
        reentrant();
        var built = source.engagement(limits.maximumNativeBytes());
        var value = built.engagement().orElse(null);
        boolean published = false;
        try {
            if (built.status() == Status.ABSENT) {
                if (value != null)
                    throw new LinkageError("Unexpected native engagement for absent snapshot");
                return Optional.empty();
            }
            if (built.status() != Status.READY)
                throw new EngagementException(built.status(), null);
            if (value == null)
                throw new LinkageError("Missing native engagement snapshot");
            // Fixed facts: O(1) facade/copy state, independent of model or world size.
            // Actual native capture/query work and VM/allocator metadata are excluded.
            var result =
                Optional.<MovementEngagement>of(new BoundEngagement(value, value.inspect()));
            published = true;
            return result;
        } finally {
            if (!published && value != null)
                value.close();
        }
    }
    /** A typed capability for synchronous native consumers; copied Info cannot mint it. */
    public static NativeEngagement nativeSnapshot(MovementEngagement snapshot) {
        if (!(Objects.requireNonNull(snapshot) instanceof BoundEngagement bound))
            throw new IllegalArgumentException("An RGN JNI engagement snapshot is required");
        reentrant();
        bound.value.checkOpen(); // Same owner checks, without a redundant native Info/DTO query.
        return bound.value;
    }
    @Override
    public Info info() {
        return info;
    }
    @Override
    public BoundsResult bounds(double begin, double end, QueryLimits limits) {
        Objects.requireNonNull(limits);
        reentrant();
        var result = value.bounds(
            begin, end,
            new NativeEngagement.Limits(limits.maximumWork(), limits.maximumScratchBytes()));
        if (result.failure().isPresent())
            throw new EngagementException(Status.CALLBACK_FAILURE, result.failure().orElseThrow());
        return new BoundsResult(result.status(), result.detail(), result.bounds(), result.work(),
                                result.peakBytes());
    }
    @Override
    public void close() {
        reentrant();
        value.close();
    }
}

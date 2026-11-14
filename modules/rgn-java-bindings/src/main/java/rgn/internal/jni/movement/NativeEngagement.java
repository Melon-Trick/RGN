// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.movement;

import java.util.Objects;
import java.util.Optional;
import rgn.geometry.Bounds;
import rgn.internal.jni.support.NativeOwner;
import rgn.internal.jni.motion.avoidance.NativeAvoidance;
import rgn.movement.MovementStatus;
import rgn.movement.Observation;
import rgn.support.Status;

/** Actual receipt-backed native snapshot. Owns its model, never a session/world/grant. */
public final class NativeEngagement
    extends NativeOwner implements NativeAvoidance.EngagementSource {
    public record
        Info(Observation observation, long receiptSequence, double remaining, long handleBytes) {}
    public record Build(Status status, long handleBytes, Optional<NativeEngagement> engagement) {}
    public record Limits(long work, long scratchBytes) {
        public Limits {
            if (work < 0 || scratchBytes < 0)
                throw new IllegalArgumentException("Negative bounds limit");
        }
    }
    public record Query(Status status, MovementStatus detail, long work, long peakBytes,
                        Optional<Bounds> bounds, Optional<Throwable> failure) {}
    private NativeEngagement(long handle) { super(handle); }
    public Info inspect() {
        long handle = enter();
        try {
            return inspectValue(handle);
        } finally {
            leave();
        }
    }
    public Query bounds(double begin, double end, Limits limits) {
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return boundsValue(handle, begin, end, limits);
        } finally {
            leave();
        }
    }
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    private static native Info inspectValue(long handle);
    private static native Query boundsValue(long handle, double begin, double end, Limits limits);
    private static native void destroyValue(long handle);
}

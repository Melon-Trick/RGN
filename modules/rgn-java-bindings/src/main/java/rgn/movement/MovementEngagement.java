// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement;

import java.util.Optional;
import rgn.geometry.Bounds;
import rgn.support.Status;

/** Receipt-backed native snapshot, never an execution authority or a promise of future effects.
 * Close explicitly on its owner thread. The selected host model and its callbacks remain alive;
 * no extra plan/world/geometry root is added. Objects captured by host callbacks may stay
 * alive with that model. Host callbacks remain cooperative. */
public interface MovementEngagement extends AutoCloseable {
    record Limits(long maximumNativeBytes, long maximumWireBytes) {
        public Limits {
            if (maximumNativeBytes < 0 || maximumWireBytes < 0)
                throw new IllegalArgumentException("Negative engagement capture limit");
        }
    }
    record QueryLimits(long maximumWork, long maximumScratchBytes) {
        public QueryLimits {
            if (maximumWork < 0 || maximumScratchBytes < 0)
                throw new IllegalArgumentException("Negative engagement query limit");
        }
    }
    /** Copied facts survive close. Byte counts exclude VM/allocator metadata and shared model data. */
    record Info(Observation observation, long receiptSequence, double remaining, long nativeBytes,
                long wireBytes) {}
    record BoundsResult(Status status, MovementStatus detail, Optional<Bounds> bounds, long work,
                        long peakBytes) {}
    final class EngagementException extends RuntimeException {
        private final Status status;
        public EngagementException(Status status, Throwable cause) {
            super("Engagement operation failed: " + status, cause);
            this.status = status;
        }
        public Status status() { return status; }
    }
    Info info();
    /** Time offsets from the applied observation; same frame and units as the native model.
     * The result encloses the reference, not the complete body. No execution grant is renewed. */
    BoundsResult bounds(double begin, double end, QueryLimits limits);
    void close();
}

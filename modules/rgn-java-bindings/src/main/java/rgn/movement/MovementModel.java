// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement;

import java.util.Optional;
import rgn.internal.runtime.movement.NativeMovementModel;
import rgn.support.Revision;
import rgn.support.Status;

/** One configured native model. A capture owns a reference, never an execution authority. */
public interface MovementModel extends AutoCloseable {
    record Info(Revision model, MovementStatus detail, long work, long conversionPeakBytes,
                long handleBytes, long wireBytes) {}
    record Limits(long maximumHandleBytes, long conversionBytes, long work, long maximumWireBytes) {
        public Limits {
            if (maximumHandleBytes < 0 || conversionBytes < 0 || work < 0 || maximumWireBytes < 0)
                throw new IllegalArgumentException("Negative model quota");
        }
    }
    record CaptureLimits(long maximumHandleBytes, long maximumKeyBytes, long maximumWireBytes) {
        public CaptureLimits {
            if (maximumHandleBytes < 0 || maximumKeyBytes < 0 || maximumWireBytes < 0)
                throw new IllegalArgumentException("Negative capture quota");
        }
    }
    record Build(Status status, Info info, Optional<MovementModel> model) {}
    /** The trace owns its own native cap; conversion, handle and FFM payload have separate caps. */
    static Build sampled(Revision world, long body, SampledMovement trace, Limits limits) {
        return NativeMovementModel.sampled(world, body, trace, limits);
    }
    /** Copied creation facts, valid after close. Excludes previously shared model/host/VM storage. */
    Info info();
    @Override void close();
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.smoothing;

import java.util.Objects;
import java.util.Optional;
import rgn.internal.runtime.smoothing.NativeSmoothingRegistry;
import rgn.support.Status;

/** Reusable native passes. Thread-confined; callbacks remain retained until successful close. */
public interface SmoothingRegistry extends AutoCloseable {
    /** Native logical bytes exclude tree/allocator metadata, integrated entries and host state.
     * Wire bounds each setup call; pass inspection/reshape have their own explicit bounds. */
    record Limits(long maximumStrategies, long maximumKeyBytes, long maximumBytes, long work,
                  long maximumWireBytes) {
        public Limits {
            if (maximumStrategies < 0 || maximumKeyBytes < 0 || maximumBytes < 0 || work < 0 ||
                maximumWireBytes < 0)
                throw new IllegalArgumentException("Negative smoothing registry limits");
        }
    }
    record Report(Status status, long strategies, long keyBytes, long logicalBytes, long work,
                  long wireBytes) {}
    record Build(Report report, Optional<SmoothingRegistry> registry) {}
    final class RegistryException extends RuntimeException {
        private final Status status;
        public RegistryException(Status status) {
            super("Smoothing registry: " + status);
            this.status = Objects.requireNonNull(status);
        }
        public Status status() {
            return status;
        }
    }
    static Build create(Limits limits) {
        return NativeSmoothingRegistry.create(Objects.requireNonNull(limits));
    }
    Report add(String key, SmoothingPass.Strategy strategy);
    Report inspect();
    @Override void close();
}

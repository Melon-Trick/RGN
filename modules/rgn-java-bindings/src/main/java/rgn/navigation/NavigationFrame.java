// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation;

import java.util.Optional;

/** Native cooperative planning slice. A finished search can still await physical validation. */
public record
    NavigationFrame(Stop stop, Limits limits, long steps, long elapsedNanos, Usage preparation,
                    Usage repair, Usage validation, long workLimit, long workUsed,
                    Optional<Memory> memory, boolean validationPending, boolean overran) {
    public enum Stop { UNSUPPORTED, INVALID_LIMITS, STEP_LIMIT, TIME_LIMIT, SETTLED }

    /** Zero steps or time leaves planning paused. A native step may overrun. */
    public record Limits(long maximumSteps, long maximumElapsedNanos) {
        public Limits {
            if (maximumSteps < 0)
                throw new IllegalArgumentException("Negative step limit");
        }
    }
    /** Stage deltas for this call. Work limit and total used remain cumulative. */
    public record Usage(long credits, long elapsedNanos) {}
    /** Includes every user of the same upstream quota. */
    public record Memory(long limit, long resident, long peak) {}
    /** The owner's report determines readiness, coverage, failure or cancellation. */
    public record Result<T>(T report, NavigationFrame frame) {}
}

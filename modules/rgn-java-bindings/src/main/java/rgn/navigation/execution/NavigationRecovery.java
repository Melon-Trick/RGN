// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.execution;

import java.util.Objects;
import java.util.Optional;

/** Native recovery policy. Replanning requires an observed stop. A regional Robot can request a bounded restart. */
public record NavigationRecovery(Optional<DeviationLimits> rejoin, Continuation afterDeviation,
                                 Continuation afterStaleInput, boolean rejoinDuringPhase) {
    public NavigationRecovery {
        Objects.requireNonNull(rejoin);
        Objects.requireNonNull(afterDeviation);
        Objects.requireNonNull(afterStaleInput);
    }
    public enum Continuation { STOP, REPLAN, WAIT_FOR_OBSERVATION }
    /** World distance and world distance/second. Zero is exact, not a fallback. */
    public record DeviationLimits(double maximumPositionError, double maximumVelocityError) {}
    public enum Action { REJOIN_PATH, STOP, STOP_THEN_REPLAN, WAIT_FOR_OBSERVATION }
    /** stopObserved comes from the native applied interruption receipt. */
    public record Report(Action action, boolean stopObserved) {}
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.dsl.navigation;

import java.util.Objects;
import java.util.Optional;
import rgn.mission.Robot;
import rgn.movement.Observation;

/** One observation. Mission time is in nanoseconds, step uses the model's time unit. */
public record Frame(long nowNanos, Observation observation, double step, long work,
                    Optional<Robot.Avoidance> avoidance) {
    public Frame {
        Objects.requireNonNull(observation);
        Objects.requireNonNull(avoidance);
    }
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.profile;

import java.util.Objects;

/**
 * Fixed inputs for the native profile resolver. Each value uses host units.
 * A preset owns its affected profile sections and grants no request rights.
 */
public sealed interface NavigationPreset {
    record Balanced() implements NavigationPreset {}
    record Responsive(long maximumSmoothingAttempts) implements NavigationPreset {}
    record Tolerances(double position, double velocity, double time) {}
    record Precise(Tolerances requested, Tolerances observationResolution)
        implements NavigationPreset {
        public Precise {
            Objects.requireNonNull(requested);
            Objects.requireNonNull(observationResolution);
        }
    }
    record Natural() implements NavigationPreset {}
    record Fastest() implements NavigationPreset {}
    record LowMemory(long searchBytes, long sequenceScratchBytes, long sequenceRetainedBytes,
                     long pathBytes) implements NavigationPreset {}
}

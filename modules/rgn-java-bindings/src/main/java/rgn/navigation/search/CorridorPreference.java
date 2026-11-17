// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.search;

import java.util.Objects;

/** Settings for the native corridor objectives. Clearance is in world units. */
public record CorridorPreference(Mode mode, double preferredClearance, double clearanceWeight)
    implements CorridorSelection {
    public enum Mode { FASTEST, CLEARANCE, BALANCED }

    public CorridorPreference { Objects.requireNonNull(mode); }

    public static CorridorPreference fastest() {
        return new CorridorPreference(Mode.FASTEST, 0, 0);
    }
    public static CorridorPreference clearance(double preferredClearance) {
        return new CorridorPreference(Mode.CLEARANCE, preferredClearance, 0);
    }
    public static CorridorPreference balanced(double preferredClearance, double clearanceWeight) {
        return new CorridorPreference(Mode.BALANCED, preferredClearance, clearanceWeight);
    }
}

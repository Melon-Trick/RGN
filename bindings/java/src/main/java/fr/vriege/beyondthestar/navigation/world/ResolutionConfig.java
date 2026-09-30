package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;

/** Native regional admission and stitching policy.
 * @param maximumRegions positive region budget
 * @param maximumConnectionGap nonnegative stitching distance
 * @param rejectOverlaps reject overlapping interiors */
public record ResolutionConfig(long maximumRegions, float maximumConnectionGap, boolean rejectOverlaps) {
    /** Validates finite limits. */
    public ResolutionConfig {
        if (maximumRegions <= 0 || !Float.isFinite(maximumConnectionGap) || maximumConnectionGap < 0)
            throw new IllegalArgumentException("invalid resolution limits");
    }
    /** Native defaults.
     * @return settings */
    public static ResolutionConfig defaults() {
        return new ResolutionConfig(
                NavigationDefaults.Volume.Resolution.MAXIMUM_REGIONS,
                NavigationDefaults.Volume.Resolution.MAXIMUM_CONNECTION_GAP,
                true);
    }
}

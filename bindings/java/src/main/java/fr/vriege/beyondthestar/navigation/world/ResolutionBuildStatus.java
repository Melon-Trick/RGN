package fr.vriege.beyondthestar.navigation.world;
/** Native publication outcome; a rejected build preserves the previous generation. */
public enum ResolutionBuildStatus {
    /** Published. */
    SUCCESS,
    /** Invalid region or build settings. */
    INVALID_REGION,
    /** Interiors overlap under the selected policy. */
    OVERLAPPING_REGIONS,
    /** Too many regions. */
    REGION_BUDGET_EXCEEDED,
    /** A volume could not be built. */
    BUILD_FAILED;
    /** Decodes a native outcome.
     * @param value ABI status
     * @return typed status */
    public static ResolutionBuildStatus fromNative(int value) {
        if (value < 0 || value >= values().length)
            throw new IllegalArgumentException("unknown resolution build status");
        return values()[value];
    }
}

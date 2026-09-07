package fr.vriege.beyondthestar.navigation.engine;

/** Last native phase reached by an atomic overlapping Ground build. */
public enum GroundLodBuildStage {
    /** Buffer, bounds or level-policy validation. */
    VALIDATION,
    /** Shared geometry capture. */
    CAPTURE,
    /** Private construction of individual levels. */
    BUILD,
    /** Atomic graph and region-handle publication. */
    PUBLICATION,
    /** Every requested level is published. */
    COMPLETE;

    static GroundLodBuildStage fromNative(int value) {
        if (value < 0 || value >= values().length)
            throw new IllegalStateException("unknown Ground LOD stage: " + value);
        return values()[value];
    }
}

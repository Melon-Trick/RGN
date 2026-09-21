package fr.vriege.beyondthestar.navigation.world;

/** Built-in native area descriptions; action identities remain application-defined. */
public enum SemanticKind {
    /** Unclassified. */
    NONE,
    /** Door. */
    DOOR,
    /** Stairs. */
    STAIRS,
    /** Water. */
    WATER,
    /** Road. */
    ROAD,
    /** Air. */
    AIR,
    /** Vent. */
    VENT,
    /** Cover. */
    COVER,
    /** Danger. */
    DANGER,
    /** Restricted. */
    RESTRICTED;
    /** Identifies this category in an admission mask.
     * @return native admission bit */
    public int mask() {
        return 1 << ordinal();
    }
}

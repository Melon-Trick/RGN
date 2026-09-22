package fr.vriege.beyondthestar.navigation.coordination;

/**
 * Built-in layout or host-supplied world-space slots.
 */
public enum FormationShape {
    /** A lateral line centered on the frame. */
    LINE,
    /** A column behind the frame origin. */
    COLUMN,
    /** Rows with the configured number of columns. */
    GRID,
    /** A leader with alternating followers behind each side. */
    WEDGE,
    /** A ring whose adjacent centers respect spacing. */
    CIRCLE,
    /** Caller-supplied world-space target slots. */
    CUSTOM;
    /**
     * Returns the stable native ABI enumeration value.
     *
     * @return native ABI value
     */
    public int nativeValue() {
        return ordinal();
    }
    /**
     * Decodes a supported native ABI enumeration value.
     *
     * @param value native ABI value
     * @return shape
     */
    public static FormationShape fromNative(int value) {
        if (value < 0 || value >= values().length) throw new IllegalArgumentException("invalid formation shape");
        return values()[value];
    }
}

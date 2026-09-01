package fr.vriege.beyondthestar.navigation;

import java.nio.charset.StandardCharsets;
import java.util.Objects;

/** Stable identifiers for built-in navigation data domains. */
public final class NavigationDomains {
    /** Built-in walkable-ground/navmesh domain. */
    public static final long GROUND = identifier("beyond-the-stars.ground");
    /** Built-in sparse volumetric navigation domain. */
    public static final long VOLUME = identifier("beyond-the-stars.volume");
    /** Built-in arbitrary-orientation surface domain. */
    public static final long SURFACE = identifier("beyond-the-stars.surface");

    private NavigationDomains() {}

    /**
     * Produces the same deterministic FNV-1a identifier as the native runtime.
     *
     * @param name non-empty, case-sensitive stable UTF-8 name
     * @return nonzero identifier suitable for native domain and action lists
     */
    public static long identifier(String name) {
        Objects.requireNonNull(name, "name");
        if (name.isEmpty()) {
            throw new IllegalArgumentException("navigation identifier name cannot be empty");
        }
        long value = 0xcbf29ce484222325L;
        for (byte element : name.getBytes(StandardCharsets.UTF_8)) {
            value ^= Byte.toUnsignedLong(element);
            value *= 0x100000001b3L;
        }
        return value == 0L ? 1L : value;
    }
}

package fr.vriege.beyondthestar.platform.minecraft.contract;

import java.util.Objects;

/** True takeoff/landing endpoints of one native off-mesh traversal connection. */
public record NavigationMeshLink(
        WorldVector start, WorldVector end, double radius, long identifier, boolean bidirectional, boolean corridor) {
    public NavigationMeshLink {
        Objects.requireNonNull(start, "start");
        Objects.requireNonNull(end, "end");
        if (!Double.isFinite(radius) || radius < 0.0) {
            throw new IllegalArgumentException("link radius must be finite and non-negative");
        }
    }
}

package fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.Objects;

/** True takeoff/landing endpoints of one native off-mesh traversal connection. */
public record NavigationMeshLink(
        WorldVector start,
        WorldVector end,
        double radius,
        long identifier,
        boolean bidirectional,
        boolean corridor,
        boolean attachmentKnown,
        boolean startAttached,
        boolean endAttached) {
    public NavigationMeshLink {
        Objects.requireNonNull(start, "start");
        Objects.requireNonNull(end, "end");
        if (!Double.isFinite(radius) || radius < 0.0) {
            throw new IllegalArgumentException("link radius must be finite and non-negative");
        }
    }

    /** Returns whether Detour connected both endpoints to traversable polygons. */
    public boolean fullyAttached() {
        return attachmentKnown && startAttached && endAttached;
    }
}

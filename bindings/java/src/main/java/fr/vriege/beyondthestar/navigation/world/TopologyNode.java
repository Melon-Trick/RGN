package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.geometry.Bounds3;
import java.util.Objects;

/** Registered coarse region.
 * @param id nonzero topology identity
 * @param bounds region bounds */
public record TopologyNode(long id, Bounds3 bounds) {
    /** Validates the region identity and bounds. */
    public TopologyNode {
        Objects.requireNonNull(bounds);
        if (id == 0) throw new IllegalArgumentException("invalid topology node");
    }
}

package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.geometry.Vec3;
import java.util.Objects;

/** Directed native connection shared by coarse routes and path traversals.
 * @param from source node
 * @param to destination node
 * @param exit source endpoint
 * @param entry destination endpoint
 * @param traversalCost nonnegative crossing cost
 * @param userData opaque unsigned payload bits */
public record TopologyPortal(long from, long to, Vec3 exit, Vec3 entry, float traversalCost, long userData) {
    /** Validates endpoint identities and crossing cost. */
    public TopologyPortal {
        Objects.requireNonNull(exit);
        Objects.requireNonNull(entry);
        if (from == 0 || to == 0 || from == to || !Float.isFinite(traversalCost) || traversalCost < 0)
            throw new IllegalArgumentException("invalid topology portal");
    }
}

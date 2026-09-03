package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.geometry.Vec3;
import java.util.Objects;

/**
 * Immutable explicit connection between two regions owned by one navigation engine.
 *
 * @param from source region
 * @param to destination region
 * @param entry source-provider endpoint
 * @param exit destination-provider endpoint
 * @param action stable application action identifier, or zero for topology only
 * @param traversalCost nonnegative high-level routing cost
 * @param bidirectional whether the reverse connection is also traversable
 * @param enabled whether planners may currently use the connection
 * @param userData opaque host metadata retained with the transition
 * @param constraint optional physical traversal envelope
 */
public record NavigationLink(
        NavigationRegion from,
        NavigationRegion to,
        Vec3 entry,
        Vec3 exit,
        long action,
        float traversalCost,
        boolean bidirectional,
        boolean enabled,
        long userData,
        NavigationLinkConstraint constraint) {
    /** Validates ownership-independent descriptor values before they cross the ABI. */
    public NavigationLink {
        Objects.requireNonNull(from, "from");
        Objects.requireNonNull(to, "to");
        Objects.requireNonNull(entry, "entry");
        Objects.requireNonNull(exit, "exit");
        Objects.requireNonNull(constraint, "constraint");
        if (!Float.isFinite(traversalCost) || traversalCost < 0.0F) {
            throw new IllegalArgumentException("traversalCost must be finite and nonnegative");
        }
    }
}

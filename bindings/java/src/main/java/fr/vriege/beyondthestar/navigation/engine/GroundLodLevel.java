package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingConfig;
import java.util.Objects;

/**
 * Complete build, streaming and selection contract for one overlapping Ground resolution.
 *
 * @param ground build and traversal settings
 * @param streaming tile and progressive-refinement settings
 * @param policy agent compatibility, selection cost and cache settings
 */
public record GroundLodLevel(GroundNavigationConfig ground, GroundStreamingConfig streaming, GroundLodPolicy policy) {
    /** Validates every composed policy. */
    public GroundLodLevel {
        Objects.requireNonNull(ground, "ground");
        Objects.requireNonNull(streaming, "streaming");
        Objects.requireNonNull(policy, "policy");
    }
}

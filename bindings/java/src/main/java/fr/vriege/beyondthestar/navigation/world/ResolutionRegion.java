package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.navigation.engine.NavigationVolumeSetup;
import java.util.Objects;
import java.util.function.Consumer;

/** Named region and complete volume policy.
 * @param name UTF-8 host label
 * @param volume bounds, resolution, padding and budgets */
public record ResolutionRegion(String name, VolumeConfig volume) {
    /** Checks required values. */
    public ResolutionRegion {
        Objects.requireNonNull(name);
        Objects.requireNonNull(volume);
    }
    /** Configures a region with the shared volume builder.
     * @param name host label
     * @param bounds region extent
     * @param configure volume settings
     * @return complete region */
    public static ResolutionRegion configure(String name, Bounds3 bounds, Consumer<NavigationVolumeSetup> configure) {
        return new ResolutionRegion(name, VolumeConfig.configure(bounds, configure));
    }
}

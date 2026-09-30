package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;
import java.util.function.Consumer;

/** Native cone geometry; invalid geometry yields an empty native result, and zero output quota is permitted.
 * @param origin cone origin
 * @param direction cone axis, normalized by native code
 * @param length cone range
 * @param halfAngleRadians cone half-angle in radians
 * @param maximumResults output count quota, not a tested-cell budget
 */
public record ConeCastQuery(Vec3 origin, Vec3 direction, float length, float halfAngleRadians, long maximumResults) {
    /** Retains required geometry values. */
    public ConeCastQuery {
        Objects.requireNonNull(origin);
        Objects.requireNonNull(direction);
        if (maximumResults < 0) throw new IllegalArgumentException("negative cone output quota");
    }
    /** Creates native defaults.
     * @return query */
    public static ConeCastQuery defaults() {
        return new ConeCastQuery(
                Vec3.ZERO,
                Vec3.FORWARD,
                NavigationDefaults.Volume.Query.CONE_LENGTH,
                NavigationDefaults.Volume.Query.CONE_HALF_ANGLE_RADIANS,
                NavigationDefaults.Volume.Query.MAXIMUM_CONE_RESULTS);
    }
    /** Configures the native query without a terminal builder call.
     * @param configure synchronous setup
     * @return query */
    public static ConeCastQuery configure(Consumer<ConeCastSetup> configure) {
        var setup = new ConeCastSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }
}

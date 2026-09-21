package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.geometry.Vec3;
import java.util.Objects;
import java.util.function.Consumer;

/** Native segment geometry; invalid radius yields a blocked result.
 * @param start segment start
 * @param end segment end
 * @param radius swept sphere radius
 * @param collectTraversal collect visited cells
 */
public record RaycastQuery(Vec3 start, Vec3 end, float radius, boolean collectTraversal) {
    /** Retains required geometry values. */
    public RaycastQuery {
        Objects.requireNonNull(start);
        Objects.requireNonNull(end);
    }
    /** Creates native defaults.
     * @param start segment start
     * @param end segment end
     * @return query */
    public static RaycastQuery between(Vec3 start, Vec3 end) {
        return new RaycastQuery(start, end, 0, false);
    }
    /** Configures the native query without a terminal builder call.
     * @param start segment start
     * @param end segment end
     * @param configure synchronous setup
     * @return query */
    public static RaycastQuery between(Vec3 start, Vec3 end, Consumer<RaycastSetup> configure) {
        var setup = new RaycastSetup(start, end);
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }
}

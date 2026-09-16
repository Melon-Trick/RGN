package fr.vriege.beyondthestar.navigation.query;

import fr.vriege.beyondthestar.geometry.Vec3;
import java.util.function.Consumer;

/**
 * Shared synchronous query contract for standalone navigation sources.
 * A source keeps its domain and lifetime rules; returned paths own their native result.
 * Engine agent navigation also starts execution and is a separate operation.
 */
public interface QueryableNavigation {
    /**
     * Searches this source with the complete immutable policy.
     * @param query endpoints and search policy
     * @return owned native path, to close explicitly
     * @throws NullPointerException if the query is null
     */
    NavigationPath findPath(PathQuery query);

    /**
     * Searches with the generated default policy.
     * @param start requested start in world units
     * @param goal requested goal in world units
     * @return owned native path, to close explicitly
     */
    default NavigationPath findPath(Vec3 start, Vec3 goal) {
        return findPath(PathQuery.between(start, goal));
    }

    /**
     * Configures and executes a query without a terminal builder call.
     * @param start requested start in world units
     * @param goal requested goal in world units
     * @param configure callback-local complete query configuration
     * @return owned native path, to close explicitly
     */
    default NavigationPath findPath(Vec3 start, Vec3 goal, Consumer<QuerySetup> configure) {
        return findPath(PathQuery.between(start, goal, configure));
    }
}

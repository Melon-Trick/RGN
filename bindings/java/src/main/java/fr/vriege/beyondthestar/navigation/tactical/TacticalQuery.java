package fr.vriege.beyondthestar.navigation.tactical;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.List;
import java.util.Objects;
import java.util.function.Consumer;

/** Shared native tactical configuration.
 * @param origin native origin
 * @param observers native observers
 * @param visibility native visibility
 * @param distanceWeight native distanceWeight
 * @param visibilityWeight native visibilityWeight
 * @param spaceWeight native spaceWeight
 * @param maximumResults native maximumResults
 */
public record TacticalQuery(
        Vec3 origin,
        List<Vec3> observers,
        VisibilityPreference visibility,
        float distanceWeight,
        float visibilityWeight,
        float spaceWeight,
        long maximumResults) {
    /** Checks representable parameters; zero construction budgets retain native diagnostic semantics. */
    public TacticalQuery {
        Objects.requireNonNull(origin, "origin");
        observers = List.copyOf(observers);
        Objects.requireNonNull(visibility, "visibility");
        if (!Float.isFinite(distanceWeight)
                || !Float.isFinite(visibilityWeight)
                || !Float.isFinite(spaceWeight)
                || maximumResults <= 0) throw new IllegalArgumentException("invalid tactical scoring limits");
    }
    /** Shared native defaults.
     * @return immutable settings */
    public static TacticalQuery defaults() {
        return new TacticalQuery(
                Vec3.ZERO,
                List.of(),
                VisibilityPreference.values()[NavigationDefaults.Planning.TacticalQuery.VISIBILITY],
                NavigationDefaults.Planning.TacticalQuery.DISTANCE_WEIGHT,
                NavigationDefaults.Planning.TacticalQuery.VISIBILITY_WEIGHT,
                NavigationDefaults.Planning.TacticalQuery.SPACE_WEIGHT,
                NavigationDefaults.Planning.TacticalQuery.MAXIMUM_RESULTS);
    }
    /** Applies fluent configuration.
     * @param configure synchronous setup
     * @return immutable settings */
    public static TacticalQuery configure(Consumer<TacticalQuerySetup> configure) {
        var setup = new TacticalQuerySetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }
}

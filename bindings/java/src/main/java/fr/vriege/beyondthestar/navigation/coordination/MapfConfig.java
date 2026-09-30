package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;
import java.util.function.Consumer;

/** Native CBS limits; sizes bound work/retained counts, not physical heap bytes.
 * @param maximumAgents native maximumAgents
 * @param maximumNodes native maximumNodes
 * @param maximumPortals native maximumPortals
 * @param maximumTimeSteps native maximumTimeSteps
 * @param maximumHighLevelNodes native maximumHighLevelNodes
 * @param maximumLowLevelStates native maximumLowLevelStates
 * @param maximumExpansions native maximumExpansions
 * @param maximumRetainedSteps native maximumRetainedSteps
 * @param timeStepSeconds native timeStepSeconds
 */
public record MapfConfig(
        long maximumAgents,
        long maximumNodes,
        long maximumPortals,
        long maximumTimeSteps,
        long maximumHighLevelNodes,
        long maximumLowLevelStates,
        long maximumExpansions,
        long maximumRetainedSteps,
        double timeStepSeconds) {
    /** Validates and retains the supplied record components. */
    public MapfConfig {
        if (maximumAgents <= 0
                || maximumNodes <= 0
                || maximumPortals <= 0
                || maximumTimeSteps <= 0
                || maximumHighLevelNodes <= 0
                || maximumLowLevelStates <= 0
                || maximumExpansions <= 0
                || maximumRetainedSteps <= 0
                || maximumTimeSteps >= 4294967295L
                || maximumNodes > Long.MAX_VALUE / (maximumTimeSteps + 1)
                || maximumAgents > Long.MAX_VALUE / maximumTimeSteps
                || !Double.isFinite(timeStepSeconds)
                || timeStepSeconds <= 0
                || !Double.isFinite(timeStepSeconds * maximumTimeSteps))
            throw new IllegalArgumentException("invalid MAPF limits");
    }
    /**
     * Returns the defaults generated from the shared native configuration schema.
     *
     * @return shared defaults
     */
    public static MapfConfig defaults() {
        return new MapfConfig(
                NavigationDefaults.Pathfinding.Mapf.MAXIMUM_AGENTS,
                NavigationDefaults.Pathfinding.Mapf.MAXIMUM_NODES,
                NavigationDefaults.Pathfinding.Mapf.MAXIMUM_PORTALS,
                NavigationDefaults.Pathfinding.Mapf.MAXIMUM_TIME_STEPS,
                NavigationDefaults.Pathfinding.Mapf.MAXIMUM_HIGH_LEVEL_NODES,
                NavigationDefaults.Pathfinding.Mapf.MAXIMUM_LOW_LEVEL_STATES,
                NavigationDefaults.Pathfinding.Mapf.MAXIMUM_EXPANSIONS,
                NavigationDefaults.Pathfinding.Mapf.MAXIMUM_RETAINED_STEPS,
                NavigationDefaults.Pathfinding.Mapf.TIME_STEP_SECONDS);
    }
    /**
     * Creates an immutable configuration through fluent input.
     *
     * @param configure fluent settings
     * @return immutable settings
     */
    public static MapfConfig configure(Consumer<MapfSetup> configure) {
        var setup = new MapfSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }
}

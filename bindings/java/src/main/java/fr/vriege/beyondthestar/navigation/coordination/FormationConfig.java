package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;
import java.util.function.Consumer;

/**
 * Immutable native formation input.
 * @param maximumAgents maximumAgents
 * @param maximumSlots maximumSlots
 * @param maximumEvaluations maximumEvaluations
 * @param shape shape
 * @param columns columns
 * @param spacing spacing
 * @param corridorWidth corridorWidth
 * @param clearanceMargin clearanceMargin
 * @param switchPenalty switchPenalty
 * @param maximumAssignments maximum distinct matching candidates
 */
public record FormationConfig(
        long maximumAgents,
        long maximumSlots,
        long maximumEvaluations,
        FormationShape shape,
        long columns,
        float spacing,
        float corridorWidth,
        float clearanceMargin,
        double switchPenalty,
        long maximumAssignments) {
    /** Compatibility constructor: preserve one matching for legacy configuration.
     * @param maximumAgents agent quota
     * @param maximumSlots slot quota
     * @param maximumEvaluations shared work quota
     * @param shape layout
     * @param columns layout columns
     * @param spacing preferred spacing
     * @param corridorWidth passage width
     * @param clearanceMargin extra separation
     * @param switchPenalty reassignment penalty
     */
    public FormationConfig(
            long maximumAgents,
            long maximumSlots,
            long maximumEvaluations,
            FormationShape shape,
            long columns,
            float spacing,
            float corridorWidth,
            float clearanceMargin,
            double switchPenalty) {
        this(
                maximumAgents,
                maximumSlots,
                maximumEvaluations,
                shape,
                columns,
                spacing,
                corridorWidth,
                clearanceMargin,
                switchPenalty,
                1);
    }
    /** Validates and retains the supplied record components. */
    public FormationConfig {
        Objects.requireNonNull(shape);
        if (maximumAgents <= 0
                || maximumSlots <= 0
                || maximumSlots == Long.MAX_VALUE
                || maximumAgents > Long.MAX_VALUE / maximumSlots
                || maximumEvaluations <= 0
                || maximumAssignments <= 0
                || columns <= 0
                || !Float.isFinite(spacing)
                || spacing <= 0
                || !Float.isFinite(corridorWidth)
                || corridorWidth < 0
                || !Float.isFinite(clearanceMargin)
                || clearanceMargin < 0
                || !Double.isFinite(switchPenalty)
                || switchPenalty < 0) throw new IllegalArgumentException("invalid formation settings");
    }
    /**
     * Creates an immutable configuration through fluent input.
     *
     * @param configure fluent input
     * @return immutable input
     */
    public static FormationConfig configure(Consumer<FormationSetup> configure) {
        var setup = new FormationSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }
    /**
     * Returns the defaults generated from the shared native configuration schema.
     *
     * @return shared defaults
     */
    public static FormationConfig defaults() {
        return new FormationConfig(
                NavigationDefaults.Pathfinding.Formation.MAXIMUM_AGENTS,
                NavigationDefaults.Pathfinding.Formation.MAXIMUM_SLOTS,
                NavigationDefaults.Pathfinding.Formation.MAXIMUM_EVALUATIONS,
                FormationShape.fromNative(NavigationDefaults.Pathfinding.Formation.SHAPE),
                NavigationDefaults.Pathfinding.Formation.COLUMNS,
                NavigationDefaults.Pathfinding.Formation.SPACING,
                NavigationDefaults.Pathfinding.Formation.CORRIDOR_WIDTH,
                NavigationDefaults.Pathfinding.Formation.CLEARANCE_MARGIN,
                NavigationDefaults.Pathfinding.Formation.SWITCH_PENALTY,
                NavigationDefaults.Pathfinding.Formation.MAXIMUM_ASSIGNMENTS);
    }
}

package fr.vriege.beyondthestar.navigation.planners;

import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativeHandles;
import fr.vriege.beyondthestar.internal.NativePlanner;
import fr.vriege.beyondthestar.navigation.SearchAlgorithm;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.function.Consumer;

/** Factories for built-in and host planners and their generational registry. */
@SuppressWarnings("exports")
public final class NavigationPlanners {
    private final NativeFunctions functions;
    /** Infrastructure constructor.
     * @param functions native runtime
     * @hidden */
    public NavigationPlanners(NativeFunctions functions) {
        this.functions = functions;
    }

    static NavigationPlanner wrap(NativeFunctions functions, MemorySegment handle) {
        return NativeHandles.adopt(handle, value -> new NavigationPlanner(functions, value), functions::plannerDestroy);
    }
    /** Creates a built-in search implementation. Its algorithm overrides the query's algorithm.
     *
     * @param algorithm selected search
     * @return owned planner */
    public NavigationPlanner builtin(SearchAlgorithm algorithm) {
        try (Arena arena = Arena.ofConfined()) {
            return wrap(
                    functions,
                    functions.plannerBuiltin((Objects.requireNonNull(algorithm).ordinal() + 1), arena));
        }
    }
    /** Configures and retains a host planner.
     * @param configure synchronous setup
     * @return owned planner */
    public NavigationPlanner custom(Consumer<PlannerSetup> configure) {
        var setup = new PlannerSetup();
        Objects.requireNonNull(configure).accept(setup);
        return wrap(functions, NativePlanner.create(functions, setup));
    }
    /** Creates an empty registry.
     * @return owned registry */
    public PlannerRegistry registry() {
        return NativeHandles.create(
                functions::plannerRegistryCreate,
                value -> new PlannerRegistry(functions, value),
                functions::plannerRegistryDestroy);
    }
}

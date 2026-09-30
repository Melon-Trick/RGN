package fr.vriege.beyondthestar.navigation.planners;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.query.planner.NativePlanner;
import fr.vriege.beyondthestar.navigation.SearchAlgorithm;
import fr.vriege.beyondthestar.navigation.events.NavigationEvents;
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
        return NativeHandles.adopt(
                handle, value -> new NavigationPlanner(functions, value), functions.planner()::plannerDestroy);
    }
    /** Creates a built-in search implementation. Its algorithm overrides the query's algorithm.
     *
     * @param algorithm selected search
     * @return owned planner */
    public NavigationPlanner builtin(SearchAlgorithm algorithm) {
        try (Arena arena = Arena.ofConfined()) {
            return wrap(
                    functions,
                    functions
                            .planner()
                            .plannerBuiltin((Objects.requireNonNull(algorithm).ordinal() + 1), arena));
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
    /** Creates an event-publishing planner registry.
     * @param events retained native stream in this SDK
     * @return owned registry */
    public PlannerRegistry registry(NavigationEvents events) {
        return Objects.requireNonNull(events)
                .borrow(
                        functions,
                        owner -> NativeHandles.create(
                                arena -> functions.planner().plannerRegistryCreateWithEvents(owner, arena),
                                value -> new PlannerRegistry(functions, value),
                                functions.planner()::plannerRegistryDestroy));
    }
    /** Creates an empty registry.
     * @return owned registry */
    public PlannerRegistry registry() {
        return NativeHandles.create(
                functions.planner()::plannerRegistryCreate,
                value -> new PlannerRegistry(functions, value),
                functions.planner()::plannerRegistryDestroy);
    }
}

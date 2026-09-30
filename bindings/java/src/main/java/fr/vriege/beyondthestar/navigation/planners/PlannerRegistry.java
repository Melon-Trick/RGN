package fr.vriege.beyondthestar.navigation.planners;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.runtime.NativeResource;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.Optional;

/** Generational registry; tokens are scoped to their issuing registry. */
@SuppressWarnings("exports")
public final class PlannerRegistry extends NativeResource {
    /** Opaque registration identity; it does not retain the registered planner. */
    public static final class Registration {
        private final PlannerRegistry owner;
        private final long value;

        private Registration(PlannerRegistry owner, long value) {
            this.owner = owner;
            this.value = value;
        }
    }
    /** Infrastructure constructor.
     * @param functions native runtime
     * @param handle owned handle
     * @hidden */
    public PlannerRegistry(NativeFunctions functions, MemorySegment handle) {
        super(functions, handle);
    }

    private long id(Registration registration) {
        if (Objects.requireNonNull(registration).owner != this)
            throw new IllegalArgumentException("registration belongs to another registry");
        return registration.value;
    }
    /** Retains a planner independently of its original handle.
     * @param planner implementation
     * @return registration token */
    public Registration register(NavigationPlanner planner) {
        try (Arena arena = Arena.ofConfined()) {
            var output = arena.allocate(JAVA_LONG);
            nativeFunctions().planner().plannerRegistryRegister(handle(), handleOf(planner), output);
            return new Registration(this, output.get(JAVA_LONG, 0));
        }
    }
    /** Removes a live generation.
     * @param registration token
     * @return whether removed */
    public boolean unregister(Registration registration) {
        int status = nativeFunctions().planner().plannerRegistryUnregister(handle(), id(registration));
        if (status == NativeStatus.NOT_READY.nativeValue()) return false;
        nativeFunctions().check(status);
        return true;
    }
    /** Resolves an independently retained planner.
     * @param registration token
     * @return planner or empty for stale tokens */
    public Optional<NavigationPlanner> resolve(Registration registration) {
        try (Arena arena = Arena.ofConfined()) {
            var output = arena.allocate(ADDRESS);
            int status = nativeFunctions().planner().plannerRegistryResolve(handle(), id(registration), output);
            if (status == NativeStatus.NOT_READY.nativeValue()) return Optional.empty();
            nativeFunctions().check(status);
            return Optional.of(NavigationPlanners.wrap(nativeFunctions(), output.get(ADDRESS, 0)));
        }
    }
    /** Tests whether a generation remains registered.
     * @param registration token
     * @return present */
    public boolean contains(Registration registration) {
        try (Arena arena = Arena.ofConfined()) {
            var output = arena.allocate(JAVA_INT);
            nativeFunctions().planner().plannerRegistryContains(handle(), id(registration), output);
            return output.get(JAVA_INT, 0) != 0;
        }
    }
    /** Returns current registration count.
     * @return count */
    public long size() {
        try (Arena arena = Arena.ofConfined()) {
            var output = arena.allocate(JAVA_LONG);
            nativeFunctions().planner().plannerRegistryGetCount(handle(), output);
            return output.get(JAVA_LONG, 0);
        }
    }
    /** Removes all registrations; resolved planners remain usable. */
    public void clear() {
        nativeFunctions().planner().plannerRegistryClear(handle());
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().planner().plannerRegistryDestroy(value);
    }
}

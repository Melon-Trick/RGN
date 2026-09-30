package fr.vriege.beyondthestar.navigation.coordination;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.NavigationTransform;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.coordination.formation.NativeFormation;
import fr.vriege.beyondthestar.internal.execution.SerializedNativeJob;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Objects;

/**
 * Native bounded formation placement, with independently cancellable execution.
 * Targets still require routing, terrain validation and reservations before execution.
 */
@SuppressWarnings("exports")
public final class FormationJob extends SerializedNativeJob {
    private final FormationConfig config;

    private FormationJob(NativeFunctions functions, MemorySegment handle, FormationConfig config) {
        super(functions, handle);
        this.config = config;
    }

    /**
     * Infrastructure factory.
     * @param functions runtime
     * @param config settings
     * @return owned job
     * @hidden
     */
    public static FormationJob create(NativeFunctions functions, FormationConfig config) {
        Objects.requireNonNull(config);
        return NativeHandles.create(
                arena -> {
                    var settings = NativeFormation.writeSettings(arena, config);
                    var output = arena.allocate(ADDRESS);
                    functions.formation().formationCreate(settings, output);
                    return output.get(ADDRESS, 0);
                },
                value -> new FormationJob(functions, value, config),
                functions.formation()::formationDestroy);
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().formation().formationDestroy(value);
    }

    /**
     * Sets the placement origin and orientation using the shared rigid transform.
     *
     * @param frame placement origin and orientation
     * @return this job
     */
    public FormationJob frame(NavigationTransform frame) {
        Objects.requireNonNull(frame);
        return exclusive(value -> {
            try (var arena = Arena.ofConfined()) {
                nativeFunctions().formation().formationFrame(value, NativeGeometry.writeTransform(arena, frame));
                return this;
            }
        });
    }

    /**
     * Adds a uniquely identified agent before execution.
     *
     * @param agent unique owner and body
     * @return this job
     */
    public FormationJob add(FormationAgent agent) {
        Objects.requireNonNull(agent);
        return exclusive(value -> {
            try (var arena = Arena.ofConfined()) {
                var data = arena.allocate(NativeAbi.FormationAgent.SIZE, 8);
                data.set(JAVA_LONG, NativeAbi.FormationAgent.ID, agent.id());
                NativeGeometry.writeVec3(data, NativeAbi.FormationAgent.POSITION, agent.position());
                data.set(JAVA_FLOAT, NativeAbi.FormationAgent.RADIUS, agent.radius());
                data.set(JAVA_FLOAT, NativeAbi.FormationAgent.MAXIMUM_SPEED, agent.maximumSpeed());
                data.set(JAVA_LONG, NativeAbi.FormationAgent.PREVIOUS_SLOT, agent.previousSlot());
                nativeFunctions().formation().formationAdd(value, data);
                return this;
            }
        });
    }

    /**
     * Copies world-space candidate slots before execution.
     *
     * @param slots custom world-space targets with disjoint capacity spheres
     * @return this job
     */
    public FormationJob slots(List<FormationSlot> slots) {
        Objects.requireNonNull(slots);
        if (slots.size() > config.maximumSlots()) throw new IllegalArgumentException("formation slot quota");
        var copy = List.copyOf(slots);
        return exclusive(value -> {
            try (var arena = Arena.ofConfined()) {
                var data = NativeFormation.writeSlots(arena, copy);
                nativeFunctions().formation().formationSlots(value, data, copy.size());
                return this;
            }
        });
    }

    /**
     * Empty restores distance/speed costs. Positive infinity forbids a pair.
     * @param costs row-major input-agent/input-slot costs
     * @return this job
     */
    public FormationJob costs(double[] costs) {
        Objects.requireNonNull(costs);
        if (costs.length > Math.multiplyExact(config.maximumAgents(), config.maximumSlots()))
            throw new IllegalArgumentException("formation cost quota");
        var copy = costs.clone();
        return exclusive(value -> {
            try (var arena = Arena.ofConfined()) {
                var data = arena.allocateFrom(JAVA_DOUBLE, copy);
                nativeFunctions().formation().formationCosts(value, data, copy.length);
                return this;
            }
        });
    }

    /**
     * Executes the one-shot native query synchronously.
     *
     * @param timeoutSeconds positive deadline duration, zero disables it
     * @return completed diagnostics
     */
    public FormationInfo execute(double timeoutSeconds) {
        if (!Double.isFinite(timeoutSeconds) || timeoutSeconds < 0)
            throw new IllegalArgumentException("invalid timeout");
        return exclusive(value -> {
            nativeFunctions().formation().formationExecute(value, timeoutSeconds);
            return readInfo(value);
        });
    }

    /** Advances to the next distinct matching in nondecreasing cost order.
     * The initial deadline and total evaluation/candidate quotas remain shared.
     * Exhaustion reports NO_PATH; reaching a quota reports BUDGET_EXCEEDED.
     * @return next matching diagnostics
     */
    public FormationInfo next() {
        return exclusive(value -> {
            nativeFunctions().formation().formationNext(value);
            return readInfo(value);
        });
    }

    /**
     * May be called while execute or next is running.
     */
    public void cancel() {
        withBorrowedHandle(value -> {
            nativeFunctions().formation().formationCancel(value);
            return null;
        });
    }

    /**
     * Returns diagnostics after the native query completes.
     *
     * @return completed native diagnostics
     */
    public FormationInfo info() {
        return exclusive(this::readInfo);
    }

    private FormationInfo readInfo(MemorySegment value) {
        try (var arena = Arena.ofConfined()) {
            var data = NativeStructures.structure(arena, NativeAbi.FormationInfo.SIZE);
            nativeFunctions().formation().formationInfo(value, data);
            return NativeFormation.readInfo(data);
        }
    }

    /**
     * Copies the completed result into Java-owned values.
     *
     * @return copied targets in input-agent order; an unsuccessful result has no targets
     */
    public FormationResult result() {
        return exclusive(value -> {
            var info = readInfo(value);
            try (var arena = Arena.ofConfined()) {
                var data = arena.allocate(
                        Math.multiplyExact(info.assignmentCount(), NativeAbi.FormationAssignment.SIZE), 8);
                nativeFunctions().formation().formationCopyAssignments(value, 0, info.assignmentCount(), data);
                return new FormationResult(info, NativeFormation.readAssignments(data, info.assignmentCount()));
            }
        });
    }
}

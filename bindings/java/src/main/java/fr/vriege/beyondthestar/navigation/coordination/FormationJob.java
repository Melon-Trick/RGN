package fr.vriege.beyondthestar.navigation.coordination;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.NavigationTransform;
import fr.vriege.beyondthestar.internal.NativeAbi;
import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativeGeometry;
import fr.vriege.beyondthestar.internal.NativeHandles;
import fr.vriege.beyondthestar.internal.NativeMemory;
import fr.vriege.beyondthestar.internal.SerializedNativeJob;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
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
                    var settings = NativeMemory.structure(arena, NativeAbi.FormationSettings.SIZE);
                    settings.set(JAVA_LONG, NativeAbi.FormationSettings.MAXIMUM_AGENTS, config.maximumAgents());
                    settings.set(JAVA_LONG, NativeAbi.FormationSettings.MAXIMUM_SLOTS, config.maximumSlots());
                    settings.set(
                            JAVA_LONG, NativeAbi.FormationSettings.MAXIMUM_EVALUATIONS, config.maximumEvaluations());
                    settings.set(
                            JAVA_INT,
                            NativeAbi.FormationSettings.SHAPE,
                            config.shape().nativeValue());
                    settings.set(JAVA_LONG, NativeAbi.FormationSettings.COLUMNS, config.columns());
                    settings.set(JAVA_FLOAT, NativeAbi.FormationSettings.SPACING, config.spacing());
                    settings.set(JAVA_FLOAT, NativeAbi.FormationSettings.CORRIDOR_WIDTH, config.corridorWidth());
                    settings.set(JAVA_FLOAT, NativeAbi.FormationSettings.CLEARANCE_MARGIN, config.clearanceMargin());
                    settings.set(JAVA_DOUBLE, NativeAbi.FormationSettings.SWITCH_PENALTY, config.switchPenalty());
                    var output = arena.allocate(ADDRESS);
                    functions.formationCreate(settings, output);
                    return output.get(ADDRESS, 0);
                },
                value -> new FormationJob(functions, value, config),
                functions::formationDestroy);
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().formationDestroy(value);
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
                nativeFunctions().formationFrame(value, NativeGeometry.writeTransform(arena, frame));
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
                NativeMemory.writeVec3(data, NativeAbi.FormationAgent.POSITION, agent.position());
                data.set(JAVA_FLOAT, NativeAbi.FormationAgent.RADIUS, agent.radius());
                data.set(JAVA_FLOAT, NativeAbi.FormationAgent.MAXIMUM_SPEED, agent.maximumSpeed());
                data.set(JAVA_LONG, NativeAbi.FormationAgent.PREVIOUS_SLOT, agent.previousSlot());
                nativeFunctions().formationAdd(value, data);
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
                var data = arena.allocate(Math.multiplyExact((long) copy.size(), NativeAbi.FormationSlot.SIZE), 8);
                for (int i = 0; i < copy.size(); ++i) {
                    long offset = (long) i * NativeAbi.FormationSlot.SIZE;
                    var slot = copy.get(i);
                    data.set(JAVA_LONG, offset + NativeAbi.FormationSlot.ID, slot.id());
                    NativeMemory.writeVec3(data, offset + NativeAbi.FormationSlot.POSITION, slot.position());
                    data.set(JAVA_FLOAT, offset + NativeAbi.FormationSlot.CLEARANCE, slot.clearance());
                }
                nativeFunctions().formationSlots(value, data, copy.size());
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
                nativeFunctions().formationCosts(value, data, copy.length);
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
            nativeFunctions().formationExecute(value, timeoutSeconds);
            return readInfo(value);
        });
    }

    /**
     * May be called while execute is running.
     */
    public void cancel() {
        withBorrowedHandle(value -> {
            nativeFunctions().formationCancel(value);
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
            var data = NativeMemory.structure(arena, NativeAbi.FormationInfo.SIZE);
            nativeFunctions().formationInfo(value, data);
            return new FormationInfo(
                    PathResultStatus.values()[data.get(JAVA_INT, NativeAbi.FormationInfo.STATUS)],
                    FormationShape.fromNative(data.get(JAVA_INT, NativeAbi.FormationInfo.SHAPE)),
                    data.get(JAVA_INT, NativeAbi.FormationInfo.NARROWED) != 0,
                    data.get(JAVA_LONG, NativeAbi.FormationInfo.COLUMNS),
                    data.get(JAVA_LONG, NativeAbi.FormationInfo.EVALUATIONS),
                    data.get(JAVA_LONG, NativeAbi.FormationInfo.ASSIGNMENT_COUNT),
                    data.get(JAVA_DOUBLE, NativeAbi.FormationInfo.TOTAL_COST));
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
            var assignments = new ArrayList<FormationAssignment>(Math.toIntExact(info.assignmentCount()));
            try (var arena = Arena.ofConfined()) {
                var data = arena.allocate(
                        Math.multiplyExact(info.assignmentCount(), NativeAbi.FormationAssignment.SIZE), 8);
                nativeFunctions().formationCopyAssignments(value, 0, info.assignmentCount(), data);
                for (long i = 0; i < info.assignmentCount(); ++i) {
                    long offset = i * NativeAbi.FormationAssignment.SIZE;
                    assignments.add(new FormationAssignment(
                            data.get(JAVA_LONG, offset + NativeAbi.FormationAssignment.AGENT),
                            data.get(JAVA_LONG, offset + NativeAbi.FormationAssignment.SLOT),
                            NativeMemory.readVec3(data, offset + NativeAbi.FormationAssignment.POSITION),
                            data.get(JAVA_DOUBLE, offset + NativeAbi.FormationAssignment.COST)));
                }
            }
            return new FormationResult(info, assignments);
        });
    }
}

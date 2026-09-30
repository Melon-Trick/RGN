package fr.vriege.beyondthestar.navigation.avoidance;

import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.NavigationShape;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.internal.motion.avoidance.NativeAvoidanceIntents;
import fr.vriege.beyondthestar.internal.motion.avoidance.NativeAvoidanceMemory;
import fr.vriege.beyondthestar.internal.motion.avoidance.NativePreparedAvoidanceIntents;
import fr.vriege.beyondthestar.internal.motion.constraints.NativeTrajectoryConstraint;
import fr.vriege.beyondthestar.internal.motion.steering.NativeSteeringCodec;
import fr.vriege.beyondthestar.navigation.steering.SteeringConfig;
import fr.vriege.beyondthestar.navigation.steering.SteeringSetup;
import fr.vriege.beyondthestar.navigation.world.NavigationVolume;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Objects;
import java.util.function.BiFunction;
import java.util.function.Consumer;

/** Shared native ownership and agent operations for ORCA and ContextSteering.
 * Calls, including close, must be serialized by the host. Agent IDs belong to this system;
 * removed IDs cannot be reused. Scratch buffers are reused across ticks. The host must
 * still check its locomotion and support constraints; avoidance is not rigid-body physics.
 */
@SuppressWarnings("exports")
public abstract sealed class AvoidanceSystem extends NativeResource permits OrcaAvoidance, ContextSteering {
    /** Captures an immutable native forecast job without running it or publishing motion.
     * Capture and admission run on the owning platform thread. Virtual threads cannot
     * own captures because their native carrier may change. The host schedules execution and
     * must join or withdraw queued work before closing the returned handle on its owner.
     * Worker execution requires explicit concurrent-read support from every native oracle.
     * @param intents complete participant intentions
     * @param config shared forecast and execution bounds
     * @param start controller capture phase
     * @param thread permitted execution thread
     * @return owned preparation or an explicit capture refusal */
    public final AvoidanceIntentCapture captureIntents(
            List<AvoidanceMotionIntent> intents,
            AvoidanceIntentConfig config,
            AvoidanceIntentCaptureStart start,
            AvoidanceIntentExecutionThread thread) {
        return NativePreparedAvoidanceIntents.capture(
                nativeFunctions(),
                this,
                Objects.requireNonNull(intents),
                Objects.requireNonNull(config),
                start,
                thread);
    }

    /** Captures a forecast with fluent shared bounds.
     * @param intents complete participant intentions
     * @param configure forecast bounds and controls
     * @param start controller capture phase
     * @param thread permitted execution thread
     * @return owned preparation or explicit refusal */
    public final AvoidanceIntentCapture captureIntents(
            List<AvoidanceMotionIntent> intents,
            Consumer<AvoidanceIntentSetup> configure,
            AvoidanceIntentCaptureStart start,
            AvoidanceIntentExecutionThread thread) {
        return captureIntents(intents, AvoidanceIntentConfig.configured(configure), start, thread);
    }

    /** Begins a physical step, suspending only a required cold forecast.
     * A result without work is final and may already have applied movement. Otherwise
     * execute the work, keep inputs unchanged and call finishStepIn on the owner.
     * Mutations, ordinary steps and another begin invalidate the pending transaction.
     * @param intents complete current participant intentions
     * @param config shared forecast and execution bounds
     * @param thread permitted execution thread
     * @return immediate result or owned required work without body publication */
    public final AvoidanceIntentCapture beginIntentStep(
            List<AvoidanceMotionIntent> intents, AvoidanceIntentConfig config, AvoidanceIntentExecutionThread thread) {
        return NativePreparedAvoidanceIntents.begin(
                nativeFunctions(), this, Objects.requireNonNull(intents), Objects.requireNonNull(config), thread);
    }

    /** Begins a step with fluent forecast bounds.
     * @param intents complete current intentions
     * @param configure shared bounds and controls
     * @param thread permitted execution thread
     * @return immediate result or required preparation */
    public final AvoidanceIntentCapture beginIntentStep(
            List<AvoidanceMotionIntent> intents,
            Consumer<AvoidanceIntentSetup> configure,
            AvoidanceIntentExecutionThread thread) {
        return beginIntentStep(intents, AvoidanceIntentConfig.configured(configure), thread);
    }

    /** Atomically composes physical reactive avoidance and retained continuous intentions.
     * Every participant appears once. Unsupported capabilities, stale observations and
     * exhausted budgets are explicit diagnostics; no partial group is published.
     * Controllers, support callbacks and execution resources remain borrowed for the call.
     * @param intents complete participant intentions, including stationary occupations
     * @param config shared forecast and execution bounds
     * @return published composition and independent forecast diagnostics */
    public final AvoidanceIntentResult stepWithIntents(
            List<AvoidanceMotionIntent> intents, AvoidanceIntentConfig config) {
        return NativeAvoidanceIntents.step(
                nativeFunctions(), this, Objects.requireNonNull(intents), Objects.requireNonNull(config));
    }
    /** Configures and executes one collective physical tick.
     * @param intents complete participant intentions
     * @param configure fluent shared bounds
     * @return native collective admission */
    public final AvoidanceIntentResult stepWithIntents(
            List<AvoidanceMotionIntent> intents, Consumer<AvoidanceIntentSetup> configure) {
        return stepWithIntents(intents, AvoidanceIntentConfig.configured(configure));
    }

    private final Arena scratch;
    private final MemorySegment vector;
    private final MemorySegment state;
    private final MemorySegment count;
    private final MemorySegment intent;

    AvoidanceSystem(NativeFunctions functions, MemorySegment handle) {
        super(functions, handle);
        scratch = Arena.ofShared();
        try {
            vector = scratch.allocate(NativeAbi.Size.VEC3, 4);
            state = NativeStructures.structure(scratch, Math.toIntExact(NativeAbi.AvoidanceAgentState.SIZE));
            count = scratch.allocate(JAVA_LONG);
            intent = NativeStructures.structure(scratch, NativeAbi.SteeringIntent.SIZE);
        } catch (RuntimeException | Error failure) {
            scratch.close();
            throw failure;
        }
    }

    @FunctionalInterface
    interface AgentAdder {
        void add(MemorySegment system, MemorySegment position, MemorySegment config, MemorySegment output);
    }

    final <C> long addConfiguredAgent(
            Vec3 position, C config, BiFunction<Arena, C, MemorySegment> writer, AgentAdder add) {
        try (Arena arena = Arena.ofConfined()) {
            var output = arena.allocate(JAVA_LONG);
            var policy = config == null ? MemorySegment.NULL : writer.apply(arena, config);
            add.add(handle(), requireOpenVector(position), policy, output);
            return output.get(JAVA_LONG, 0);
        }
    }

    /** Removes a native participant.
     * @param agent participant to remove */
    public final void removeAgent(long agent) {
        nativeFunctions().avoidance().avoidanceRemoveAgent(handle(), agent);
    }

    /** Counts native participants.
     * @return number of active agents and obstacles */
    public final long agentCount() {
        nativeFunctions().avoidance().avoidanceGetAgentCount(handle(), count);
        return count.get(JAVA_LONG, 0);
    }

    /** Updates the observed native position.
     * @param agent participant
     * @param position new observed position
     */
    public final void setPosition(long agent, Vec3 position) {
        requireOpenVector(position);
        nativeFunctions().avoidance().avoidanceSetPosition(handle(), agent, vector);
    }

    /** Updates the velocity requested before avoidance.
     * @param agent participant
     * @param velocity desired velocity before collision avoidance
     */
    public final void setPreferredVelocity(long agent, Vec3 velocity) {
        requireOpenVector(velocity);
        nativeFunctions().avoidance().avoidanceSetPreferredVelocity(handle(), agent, vector);
    }

    /** Changes the native collision geometry.
     * @param agent participant
     * @param shape new native collision geometry
     */
    public final void setShape(long agent, NavigationShape shape) {
        Objects.requireNonNull(shape);
        try (Arena arena = Arena.ofConfined()) {
            nativeFunctions()
                    .avoidance()
                    .avoidanceSetShape(handle(), agent, NativeGeometry.writeNavigationShape(arena, shape));
        }
    }

    /** Copies the current native participant state.
     * @param agent participant
     * @return native state snapshot
     */
    public final AvoidanceAgentState state(long agent) {
        nativeFunctions().avoidance().avoidanceGetAgentState(handle(), agent, state);
        return NativeAvoidanceMemory.readState(state);
    }

    /** Computes and installs one native intent; call again when its target or observation changes.
     * @param agent participant
     * @param config intent policy
     * @param forward host forward axis for coincident targets
     */
    public final void setIntent(long agent, SteeringConfig config, Vec3 forward) {
        requireOpenVector(forward);
        NativeSteeringCodec.writeSteering(intent, Objects.requireNonNull(config));
        nativeFunctions().avoidance().avoidanceSetIntent(handle(), agent, intent, vector);
    }

    /** Configures and installs a native movement intent.
     * @param agent participant
     * @param configure intent settings
     */
    public final void setIntent(long agent, Consumer<SteeringSetup> configure) {
        setIntent(agent, SteeringSetup.configured(configure), Vec3.FORWARD);
    }

    /** Advances native avoidance constrained by a navigation volume.
     * @param volume open volume from the same SDK, borrowed only during this call
     */
    public final void step(NavigationVolume volume) {
        stepConstrained(volume, 0);
    }

    protected final void stepConstrained(NavigationVolume volume, float padding) {
        NativeResource.borrowAll(
                nativeFunctions(),
                List.of(this, Objects.requireNonNull(volume)),
                handles -> NativeTrajectoryConstraint.checked(() -> {
                    nativeFunctions().avoidance().avoidanceStep(handles.get(0), handles.get(1), padding);
                    return null;
                }));
    }

    protected final MemorySegment requireOpenVector(Vec3 value) {
        handle();
        NativeGeometry.writeVec3(vector, 0, Objects.requireNonNull(value));
        return vector;
    }

    @Override
    protected final void destroy(MemorySegment current) {
        nativeFunctions().avoidance().avoidanceDestroy(current);
    }

    @Override
    protected final void afterClose() {
        scratch.close();
    }
}

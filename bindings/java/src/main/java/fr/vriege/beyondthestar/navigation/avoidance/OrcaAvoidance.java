package fr.vriege.beyondthestar.navigation.avoidance;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.motion.avoidance.NativeAvoidanceMemory;
import fr.vriege.beyondthestar.internal.motion.avoidance.NativeAvoidanceMotion;
import fr.vriege.beyondthestar.internal.motion.constraints.NativeTrajectoryConstraint;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.navigation.world.NavigationVolume;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.function.Consumer;

/** Native three-dimensional reciprocal collision avoidance. */
@SuppressWarnings("exports")
public final class OrcaAvoidance extends AvoidanceSystem {
    /** Infrastructure constructor.
     *
     * @param functions loaded library
     *
     * @param handle owned ORCA handle
     * @hidden
     */
    public OrcaAvoidance(NativeFunctions functions, MemorySegment handle) {
        super(functions, handle);
    }

    /** Adds an agent using the simulation's default radius, speed and neighbour policy.
     *
     * @param position initial position
     *
     * @return native participant identifier
     */
    public long addAgent(Vec3 position) {
        return addNative(position, null);
    }

    /** Registers a native avoidance participant.
     *
     * @param position initial position
     *
     * @param config complete per-agent policy
     *
     * @return native participant identifier
     */
    public long addAgent(Vec3 position, OrcaAgentConfig config) {
        return addNative(position, Objects.requireNonNull(config));
    }

    /** Registers a native avoidance participant.
     *
     * @param position initial position
     *
     * @param configure per-agent settings
     *
     * @return native participant identifier
     */
    public long addAgent(Vec3 position, Consumer<OrcaAgentSetup> configure) {
        return addAgent(position, OrcaAgentConfig.configured(configure));
    }

    private long addNative(Vec3 position, OrcaAgentConfig config) {
        return addConfiguredAgent(
                position,
                config,
                NativeAvoidanceMemory::writeOrcaAgentConfig,
                nativeFunctions().avoidance()::orcaAddAgent);
    }

    /** Advances reciprocal avoidance in free space, without navigation-volume constraints. */
    public void step() {
        withBorrowedHandle(handle -> NativeTrajectoryConstraint.checked(() -> {
            nativeFunctions().avoidance().avoidanceStep(handle, MemorySegment.NULL, 0);
            return null;
        }));
    }

    /** Advances constrained native avoidance.
     *
     * @param volume navigation volume
     *
     * @param boundaryPadding extra collision margin
     */
    public void step(NavigationVolume volume, float boundaryPadding) {
        stepConstrained(volume, boundaryPadding);
    }

    /** Binds observed physical limits and retained support.
     *
     * @param agent participant
     * @param profile individual capabilities
     * @param observed actual anchor state
     * @param config native policy */
    public void observeMotion(long agent, AgentProfile profile, MovementState observed, AvoidanceMotionConfig config) {
        NativeAvoidanceMotion.observe(nativeFunctions(), this, agent, profile, observed, config);
    }
    /** Binds physical motion with fluent native configuration.
     *
     * @param agent participant
     * @param profile capabilities
     * @param observed actual anchor state
     * @param configure policy changes */
    public void observeMotion(
            long agent, AgentProfile profile, MovementState observed, Consumer<AvoidanceMotionSetup> configure) {
        observeMotion(agent, profile, observed, AvoidanceMotionConfig.configured(configure));
    }
    /** Publishes an applied observation while retaining the existing policy.
     *
     * @param agent participant
     * @param observed actual anchor state */
    public void observeMotion(long agent, MovementState observed) {
        NativeAvoidanceMotion.update(nativeFunctions(), handle(), agent, observed);
    }
    /** Returns the certified anchor state, including actual acceleration.
     *
     * @param agent observed participant
     * @return immutable state */
    public MovementState motionState(long agent) {
        return NativeAvoidanceMotion.state(nativeFunctions(), handle(), agent);
    }
    /** Restores historical unbounded avoidance for this participant.
     * @param agent participant */
    public void clearMotion(long agent) {
        nativeFunctions().avoidance().avoidanceClearMotion(handle(), agent);
    }
    /** Returns diagnostics from the last atomic native tick.
     * @return admission report */
    public AvoidanceStepResult lastStep() {
        return NativeAvoidanceMotion.last(nativeFunctions(), handle());
    }
}

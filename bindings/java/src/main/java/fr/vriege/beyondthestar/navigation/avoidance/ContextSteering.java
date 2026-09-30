package fr.vriege.beyondthestar.navigation.avoidance;

import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.NavigationShape;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.internal.motion.avoidance.NativeAvoidanceMemory;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.function.Consumer;

/** Native context-map steering with walls, social pairs and bounded recovery. */
@SuppressWarnings("exports")
public final class ContextSteering extends AvoidanceSystem {
    /** Infrastructure constructor.
     * @param functions loaded library
     * @param handle owned context steering handle
     * @hidden
     */
    public ContextSteering(NativeFunctions functions, MemorySegment handle) {
        super(functions, handle);
    }

    /** Registers a native avoidance participant.
     * @param position initial position
     * @return native participant with default settings
     */
    public long addAgent(Vec3 position) {
        return addNative(position, null);
    }

    /** Registers a native avoidance participant.
     * @param position initial position
     * @param config complete per-agent policy
     * @return native participant identifier
     */
    public long addAgent(Vec3 position, ContextAgentConfig config) {
        return addNative(position, Objects.requireNonNull(config));
    }

    /** Registers a native avoidance participant.
     * @param position initial position
     * @param configure per-agent settings
     * @return native participant identifier
     */
    public long addAgent(Vec3 position, Consumer<ContextAgentSetup> configure) {
        return addAgent(position, ContextAgentConfig.configured(configure));
    }

    private long addNative(Vec3 position, ContextAgentConfig config) {
        return addConfiguredAgent(
                position,
                config,
                NativeAvoidanceMemory::writeContextAgentConfig,
                nativeFunctions().avoidance()::contextSteeringAddAgent);
    }

    /** Registers an externally controlled obstacle; update its observed pose and velocity as needed.
     * @param position observed position
     * @param shape collision shape
     * @param velocity observed velocity
     * @return native participant identifier
     */
    public long addObstacle(Vec3 position, NavigationShape shape, Vec3 velocity) {
        try (Arena arena = Arena.ofConfined()) {
            var output = arena.allocate(JAVA_LONG);
            var motion = arena.allocate(12, 4);
            NativeGeometry.writeVec3(motion, 0, Objects.requireNonNull(velocity));
            nativeFunctions()
                    .avoidance()
                    .contextSteeringAddObstacle(
                            handle(),
                            requireOpenVector(position),
                            NativeGeometry.writeNavigationShape(arena, Objects.requireNonNull(shape)),
                            motion,
                            output);
            return output.get(JAVA_LONG, 0);
        }
    }

    /** Updates the observed native velocity.
     * @param agent participant
     * @param velocity observed velocity, including host-controlled motion
     */
    public void setVelocity(long agent, Vec3 velocity) {
        nativeFunctions().avoidance().contextSteeringSetVelocity(handle(), agent, requireOpenVector(velocity));
    }

    /** Sets a directed pair override; reversing observer and neighbour is a separate policy.
     * @param observer observing participant
     * @param neighbour observed participant
     * @param parameters social interaction policy
     */
    public void setPairParameters(long observer, long neighbour, PairParameters parameters) {
        try (Arena arena = Arena.ofConfined()) {
            nativeFunctions()
                    .avoidance()
                    .contextSteeringSetPair(
                            handle(),
                            observer,
                            neighbour,
                            NativeAvoidanceMemory.writePairParameters(arena, Objects.requireNonNull(parameters)));
        }
    }

    /** Configures a directed social interaction.
     * @param observer observing participant
     * @param neighbour observed participant
     * @param configure social interaction settings
     */
    public void setPairParameters(long observer, long neighbour, Consumer<PairSetup> configure) {
        setPairParameters(observer, neighbour, PairParameters.configured(configure));
    }

    /** Removes a directed social override.
     * @param observer observing participant
     * @param neighbour observed participant
     */
    public void clearPairParameters(long observer, long neighbour) {
        nativeFunctions().avoidance().contextSteeringClearPair(handle(), observer, neighbour);
    }
}

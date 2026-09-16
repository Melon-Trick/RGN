package fr.vriege.beyondthestar.navigation.avoidance;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.NativeAvoidanceMemory;
import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.navigation.world.NavigationVolume;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.function.Consumer;

/** Native three-dimensional reciprocal collision avoidance. */
@SuppressWarnings("exports")
public final class OrcaAvoidance extends AvoidanceSystem {
    /** Infrastructure constructor.
     * @param functions loaded library
     * @param handle owned ORCA handle
     * @hidden
     */
    public OrcaAvoidance(NativeFunctions functions, MemorySegment handle) {
        super(functions, handle);
    }

    /** Adds an agent using the simulation's default radius, speed and neighbour policy.
     * @param position initial position
     * @return native participant identifier
     */
    public long addAgent(Vec3 position) {
        return addNative(position, null);
    }

    /** Registers a native avoidance participant.
     * @param position initial position
     * @param config complete per-agent policy
     * @return native participant identifier
     */
    public long addAgent(Vec3 position, OrcaAgentConfig config) {
        return addNative(position, Objects.requireNonNull(config));
    }

    /** Registers a native avoidance participant.
     * @param position initial position
     * @param configure per-agent settings
     * @return native participant identifier
     */
    public long addAgent(Vec3 position, Consumer<OrcaAgentSetup> configure) {
        return addAgent(position, OrcaAgentConfig.configured(configure));
    }

    private long addNative(Vec3 position, OrcaAgentConfig config) {
        return addConfiguredAgent(
                position, config, NativeAvoidanceMemory::writeOrcaAgentConfig, nativeFunctions()::orcaAddAgent);
    }

    /** Advances reciprocal avoidance in free space, without navigation-volume constraints. */
    public void step() {
        nativeFunctions().avoidanceStep(handle(), MemorySegment.NULL, 0);
    }

    /** Advances constrained native avoidance.
     * @param volume navigation volume
     * @param boundaryPadding extra collision margin
     */
    public void step(NavigationVolume volume, float boundaryPadding) {
        stepConstrained(volume, boundaryPadding);
    }
}

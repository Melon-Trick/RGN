package fr.vriege.beyondthestar.internal.motion.avoidance;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.avoidance.AvoidanceAgentState;
import fr.vriege.beyondthestar.navigation.avoidance.ContextAgentConfig;
import fr.vriege.beyondthestar.navigation.avoidance.ContextConfig;
import fr.vriege.beyondthestar.navigation.avoidance.OrcaAgentConfig;
import fr.vriege.beyondthestar.navigation.avoidance.OrcaConfig;
import fr.vriege.beyondthestar.navigation.avoidance.PairParameters;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

/** Marshalling for native avoidance, kept separate from simulation ownership. */
public final class NativeAvoidanceMemory {
    private NativeAvoidanceMemory() {}

    public static MemorySegment writeOrcaConfig(Arena arena, OrcaConfig config) {
        var target = NativeStructures.structure(arena, Math.toIntExact(NativeAbi.OrcaSettings.SIZE));
        writeOrcaConfig(target, config);
        return target;
    }

    private static void writeOrcaConfig(MemorySegment target, OrcaConfig config) {
        target.set(JAVA_FLOAT, NativeAbi.OrcaSettings.TIME_STEP, config.timeStep());
        target.set(JAVA_FLOAT, NativeAbi.OrcaSettings.NEIGHBOUR_DISTANCE, config.neighbourDistance());
        target.set(JAVA_LONG, NativeAbi.OrcaSettings.MAXIMUM_NEIGHBOURS, config.maximumNeighbours());
        target.set(JAVA_FLOAT, NativeAbi.OrcaSettings.TIME_HORIZON, config.timeHorizon());
        target.set(JAVA_FLOAT, NativeAbi.OrcaSettings.DEFAULT_RADIUS, config.defaultRadius());
        target.set(JAVA_FLOAT, NativeAbi.OrcaSettings.DEFAULT_MAXIMUM_SPEED, config.defaultMaximumSpeed());
    }

    public static MemorySegment writeOrcaAgentConfig(Arena arena, OrcaAgentConfig config) {
        var target = NativeStructures.structure(arena, Math.toIntExact(NativeAbi.OrcaAgentSettings.SIZE));
        writeOrcaAgentConfig(target, config);
        return target;
    }

    private static void writeOrcaAgentConfig(MemorySegment target, OrcaAgentConfig config) {
        var shape = target.asSlice(NativeAbi.OrcaAgentSettings.SHAPE, NativeAbi.AvoidanceShape.SIZE);
        NativeStructures.initializeHeader(shape, Math.toIntExact(NativeAbi.AvoidanceShape.SIZE));
        NativeGeometry.writeNavigationShape(shape, config.shape());
        target.set(JAVA_FLOAT, NativeAbi.OrcaAgentSettings.NEIGHBOUR_DISTANCE, config.neighbourDistance());
        target.set(JAVA_FLOAT, NativeAbi.OrcaAgentSettings.TIME_HORIZON, config.timeHorizon());
        target.set(JAVA_FLOAT, NativeAbi.OrcaAgentSettings.MAXIMUM_SPEED, config.maximumSpeed());
        NativeGeometry.writeVec3(target, NativeAbi.OrcaAgentSettings.VELOCITY, config.velocity());
        target.set(JAVA_LONG, NativeAbi.OrcaAgentSettings.MAXIMUM_NEIGHBOURS, config.maximumNeighbours());
        NativeGeometry.writeVec3(
                target, NativeAbi.OrcaAgentSettings.VELOCITY_PLANE_NORMAL, config.velocityPlaneNormal());
    }

    public static MemorySegment writeContextConfig(Arena arena, ContextConfig config) {
        var target = NativeStructures.structure(arena, Math.toIntExact(NativeAbi.ContextSteeringSettings.SIZE));
        writeContextConfig(target, config);
        return target;
    }

    private static void writeContextConfig(MemorySegment target, ContextConfig config) {
        target.set(JAVA_FLOAT, NativeAbi.ContextSteeringSettings.TIME_STEP, config.timeStep());
        target.set(JAVA_FLOAT, NativeAbi.ContextSteeringSettings.PREDICTION_TIME, config.predictionTime());
        target.set(JAVA_FLOAT, NativeAbi.ContextSteeringSettings.WALL_PADDING, config.wallPadding());
        target.set(JAVA_FLOAT, NativeAbi.ContextSteeringSettings.PATH_WEIGHT, config.pathWeight());
        target.set(
                JAVA_FLOAT,
                NativeAbi.ContextSteeringSettings.VELOCITY_CONTINUITY_WEIGHT,
                config.velocityContinuityWeight());
        target.set(JAVA_FLOAT, NativeAbi.ContextSteeringSettings.STUCK_SPEED_THRESHOLD, config.stuckSpeedThreshold());
        target.set(JAVA_FLOAT, NativeAbi.ContextSteeringSettings.STUCK_DURATION, config.stuckDuration());
        target.set(JAVA_FLOAT, NativeAbi.ContextSteeringSettings.RECOVERY_DURATION, config.recoveryDuration());
        target.set(JAVA_LONG, NativeAbi.ContextSteeringSettings.MAXIMUM_NEIGHBOURS, config.maximumNeighbours());
        var defaultPair =
                target.asSlice(NativeAbi.ContextSteeringSettings.DEFAULT_PAIR, NativeAbi.ContextPairParameters.SIZE);
        NativeStructures.initializeHeader(defaultPair, Math.toIntExact(NativeAbi.ContextPairParameters.SIZE));
        writePairParameters(defaultPair, config.defaultPair());
    }

    public static MemorySegment writeContextAgentConfig(Arena arena, ContextAgentConfig config) {
        var target = NativeStructures.structure(arena, Math.toIntExact(NativeAbi.ContextAgentSettings.SIZE));
        writeContextAgentConfig(target, config);
        return target;
    }

    private static void writeContextAgentConfig(MemorySegment target, ContextAgentConfig config) {
        var shape = target.asSlice(NativeAbi.ContextAgentSettings.SHAPE, NativeAbi.AvoidanceShape.SIZE);
        NativeStructures.initializeHeader(shape, Math.toIntExact(NativeAbi.AvoidanceShape.SIZE));
        NativeGeometry.writeNavigationShape(shape, config.shape());
        target.set(JAVA_FLOAT, NativeAbi.ContextAgentSettings.MAXIMUM_SPEED, config.maximumSpeed());
        target.set(JAVA_FLOAT, NativeAbi.ContextAgentSettings.MAXIMUM_ACCELERATION, config.maximumAcceleration());
        target.set(JAVA_FLOAT, NativeAbi.ContextAgentSettings.PRIORITY, config.priority());
        target.set(
                JAVA_INT, NativeAbi.ContextAgentSettings.EXTERNALLY_CONTROLLED, config.externallyControlled() ? 1 : 0);
        target.set(JAVA_LONG, NativeAbi.ContextAgentSettings.GROUP, config.group());
    }

    public static MemorySegment writePairParameters(Arena arena, PairParameters config) {
        var target = NativeStructures.structure(arena, Math.toIntExact(NativeAbi.ContextPairParameters.SIZE));
        writePairParameters(target, config);
        return target;
    }

    private static void writePairParameters(MemorySegment target, PairParameters config) {
        target.set(JAVA_FLOAT, NativeAbi.ContextPairParameters.AVOIDANCE_WEIGHT, config.avoidanceWeight());
        target.set(JAVA_FLOAT, NativeAbi.ContextPairParameters.REPULSION_WEIGHT, config.repulsionWeight());
        target.set(JAVA_FLOAT, NativeAbi.ContextPairParameters.COHESION_WEIGHT, config.cohesionWeight());
        target.set(JAVA_FLOAT, NativeAbi.ContextPairParameters.REPULSION_DISTANCE, config.repulsionDistance());
        target.set(JAVA_FLOAT, NativeAbi.ContextPairParameters.COHESION_DISTANCE, config.cohesionDistance());
        target.set(JAVA_INT, NativeAbi.ContextPairParameters.IGNORE, config.ignore() ? 1 : 0);
    }

    public static AvoidanceAgentState readState(MemorySegment source) {
        return new AvoidanceAgentState(
                NativeGeometry.readVec3(source, NativeAbi.AvoidanceAgentState.POSITION),
                NativeGeometry.readVec3(source, NativeAbi.AvoidanceAgentState.VELOCITY),
                NativeGeometry.readVec3(source, NativeAbi.AvoidanceAgentState.PREFERRED_VELOCITY),
                source.get(JAVA_FLOAT, NativeAbi.AvoidanceAgentState.STUCK_TIME),
                source.get(JAVA_INT, NativeAbi.AvoidanceAgentState.RECOVERING) != 0);
    }
}

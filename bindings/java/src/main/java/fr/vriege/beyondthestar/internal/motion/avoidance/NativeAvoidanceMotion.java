package fr.vriege.beyondthestar.internal.motion.avoidance;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.internal.motion.constraints.NativeTrajectoryConstraint;
import fr.vriege.beyondthestar.internal.motion.control.NativeControllerCodec;
import fr.vriege.beyondthestar.internal.motion.profile.NativeAgentProfileCodec;
import fr.vriege.beyondthestar.internal.motion.schedule.NativeMotionSchedules;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.avoidance.AvoidanceMotionConfig;
import fr.vriege.beyondthestar.navigation.avoidance.AvoidanceStepResult;
import fr.vriege.beyondthestar.navigation.avoidance.AvoidanceStepStatus;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;

/** ABI transport only; all motion selection and certification remain native. */
public final class NativeAvoidanceMotion {
    private NativeAvoidanceMotion() {}

    public static void observe(
            NativeFunctions functions,
            NativeResource system,
            long agent,
            AgentProfile profile,
            MovementState state,
            AvoidanceMotionConfig config) {
        var owners = new ArrayList<NativeResource>();
        owners.add(system);
        if (config.terrain() != null) owners.add(config.terrain());
        NativeResource.borrowAll(functions, owners, handles -> {
            try (var arena = Arena.ofConfined()) {
                var p = NativeStructures.structure(arena, NativeAbi.Size.AGENT_PROFILE);
                NativeAgentProfileCodec.writeAgentProfile(arena, p, profile);
                var observed = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
                NativeControllerCodec.writeMovementState(observed, state);
                var settings = NativeStructures.structure(arena, NativeAbi.AvoidanceMotionSettings.SIZE);
                settings.set(
                        JAVA_INT,
                        NativeAbi.AvoidanceMotionSettings.ALGORITHM,
                        config.algorithm().nativeValue());
                settings.set(
                        JAVA_LONG, NativeAbi.AvoidanceMotionSettings.MAXIMUM_ITERATIONS, config.maximumIterations());
                settings.set(
                        ADDRESS,
                        NativeAbi.AvoidanceMotionSettings.TERRAIN,
                        config.terrain() == null ? MemorySegment.NULL : handles.getLast());
                settings.set(JAVA_FLOAT, NativeAbi.AvoidanceMotionSettings.CLEARANCE_RADIUS, config.clearanceRadius());
                NativeGeometry.writeVec3(
                        settings, NativeAbi.AvoidanceMotionSettings.CENTER_OFFSET, config.centerOffset());
                return NativeTrajectoryConstraint.checked(() -> {
                    functions.avoidance().avoidanceObserveMotion(handles.getFirst(), agent, p, observed, settings);
                    return null;
                });
            }
        });
    }

    public static void update(NativeFunctions functions, MemorySegment system, long agent, MovementState state) {
        try (var arena = Arena.ofConfined()) {
            var observed = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
            NativeControllerCodec.writeMovementState(observed, state);
            functions.avoidance().avoidanceUpdateMotion(system, agent, observed);
        }
    }

    public static MovementState state(NativeFunctions functions, MemorySegment system, long agent) {
        try (var arena = Arena.ofConfined()) {
            var output = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
            functions.avoidance().avoidanceMotionState(system, agent, output);
            return NativeMotionSchedules.readState(output);
        }
    }

    public static AvoidanceStepResult last(NativeFunctions functions, MemorySegment system) {
        try (var arena = Arena.ofConfined()) {
            var output = NativeStructures.structure(arena, NativeAbi.AvoidanceStepInfo.SIZE);
            functions.avoidance().avoidanceLastStep(system, output);
            return new AvoidanceStepResult(
                    AvoidanceStepStatus.fromNative(output.get(JAVA_INT, NativeAbi.AvoidanceStepInfo.STATUS)),
                    output.get(JAVA_LONG, NativeAbi.AvoidanceStepInfo.AGENT),
                    output.get(JAVA_LONG, NativeAbi.AvoidanceStepInfo.ITERATIONS));
        }
    }
}

package fr.vriege.rgn.internal.motion.schedule;

import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.internal.calls.NativeFunctions;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.framework.memory.NativeStructures;
import fr.vriege.rgn.internal.geometry.NativeGeometry;
import fr.vriege.rgn.internal.motion.control.NativeControllerCodec;
import fr.vriege.rgn.navigation.coordination.MotionSchedule;
import fr.vriege.rgn.navigation.coordination.MotionScheduleConfig;
import fr.vriege.rgn.navigation.movement.MovementState;
import fr.vriege.rgn.navigation.movement.MovementSupport;
import fr.vriege.rgn.navigation.query.PathResultStatus;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

/** Shared ABI transport for native fixed-step schedule previews. */
public final class NativeMotionSchedules {
    private NativeMotionSchedules() {}

    public static MovementState readState(MemorySegment state) {
        return new MovementState(
                NativeGeometry.readVec3(state, NativeAbi.MovementState.POSITION),
                NativeGeometry.readVec3(state, NativeAbi.MovementState.VELOCITY),
                NativeGeometry.readVec3(state, NativeAbi.MovementState.ACCELERATION),
                NativeGeometry.readVec3(state, NativeAbi.MovementState.FORWARD),
                NativeGeometry.readVec3(state, NativeAbi.MovementState.UP),
                MovementSupport.values()[state.get(JAVA_INT, NativeAbi.MovementState.SUPPORT)]);
    }

    /** Reads the exact native forecast configuration, without selecting a policy. */
    public static MotionScheduleConfig readSettings(MemorySegment settings) {
        return new MotionScheduleConfig(
                settings.get(JAVA_DOUBLE, NativeAbi.MotionScheduleSettings.START_SECONDS),
                settings.get(JAVA_FLOAT, NativeAbi.MotionScheduleSettings.TIME_STEP),
                settings.get(JAVA_LONG, NativeAbi.MotionScheduleSettings.MAXIMUM_STEPS),
                settings.get(JAVA_DOUBLE, NativeAbi.MotionScheduleSettings.GOAL_HOLD_SECONDS),
                NativeGeometry.readVec3(settings, NativeAbi.MotionScheduleSettings.CENTER_OFFSET),
                settings.get(JAVA_INT, NativeAbi.MotionScheduleSettings.BRAKING) != 0);
    }

    public static void writeSettings(MemorySegment settings, MotionScheduleConfig config) {
        settings.set(JAVA_INT, NativeAbi.MotionScheduleSettings.BRAKING, config.braking() ? 1 : 0);
        settings.set(JAVA_DOUBLE, NativeAbi.MotionScheduleSettings.START_SECONDS, config.startSeconds());
        settings.set(JAVA_FLOAT, NativeAbi.MotionScheduleSettings.TIME_STEP, config.timeStep());
        settings.set(JAVA_LONG, NativeAbi.MotionScheduleSettings.MAXIMUM_STEPS, config.maximumSteps());
        settings.set(JAVA_DOUBLE, NativeAbi.MotionScheduleSettings.GOAL_HOLD_SECONDS, config.goalHoldSeconds());
        NativeGeometry.writeVec3(settings, NativeAbi.MotionScheduleSettings.CENTER_OFFSET, config.centerOffset());
    }

    public static MotionSchedule preview(
            NativeFunctions functions,
            MemorySegment engine,
            MemorySegment agent,
            MovementState state,
            MotionScheduleConfig config) {
        return preview(config, (arena, settings, points, capacity, count, terminal, steps, status) -> {
            var initial = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
            NativeControllerCodec.writeMovementState(initial, state);
            functions
                    .engineCoordination()
                    .engineReservationTrajectory(
                            engine, agent, initial, settings, points, capacity, count, terminal, steps, status);
        });
    }

    public static MotionSchedule actionPreview(
            NativeFunctions functions, MemorySegment curve, float elapsed, MotionScheduleConfig config) {
        return preview(
                config,
                (arena, settings, points, capacity, count, terminal, steps, status) -> functions
                        .actions()
                        .actionTrajectorySchedule(
                                curve, elapsed, settings, points, capacity, count, terminal, steps, status));
    }

    @FunctionalInterface
    public interface ScheduleCall {
        void run(
                Arena arena,
                MemorySegment settings,
                MemorySegment points,
                long capacity,
                MemorySegment count,
                MemorySegment terminal,
                MemorySegment steps,
                MemorySegment status);
    }

    public static MotionSchedule preview(MotionScheduleConfig config, ScheduleCall call) {
        try (var arena = Arena.ofConfined()) {
            var settings = NativeStructures.structure(arena, NativeAbi.MotionScheduleSettings.SIZE);
            writeSettings(settings, config);
            var terminal = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
            long capacity = Math.addExact(config.maximumSteps(), 2);
            var points = arena.allocate(Math.multiplyExact(capacity, NativeAbi.TimedPoint.SIZE), 8);
            var count = arena.allocate(JAVA_LONG);
            var steps = arena.allocate(JAVA_LONG);
            var status = arena.allocate(JAVA_INT);
            call.run(arena, settings, points, capacity, count, terminal, steps, status);
            return new MotionSchedule(
                    PathResultStatus.values()[status.get(JAVA_INT, 0)],
                    NativeTimedPoints.read(points, count.get(JAVA_LONG, 0)),
                    readState(terminal),
                    steps.get(JAVA_LONG, 0));
        }
    }
}

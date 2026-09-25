package fr.vriege.beyondthestar.internal;

import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.navigation.coordination.MotionSchedule;
import fr.vriege.beyondthestar.navigation.coordination.MotionScheduleConfig;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.navigation.movement.MovementSupport;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

/** Shared ABI transport for native fixed-step schedule previews. */
public final class NativeMotionSchedules {
    private NativeMotionSchedules() {}

    public static MovementState readState(MemorySegment state) {
        return new MovementState(
                NativeMemory.readVec3(state, NativeAbi.MovementState.POSITION),
                NativeMemory.readVec3(state, NativeAbi.MovementState.VELOCITY),
                NativeMemory.readVec3(state, NativeAbi.MovementState.ACCELERATION),
                NativeMemory.readVec3(state, NativeAbi.MovementState.FORWARD),
                NativeMemory.readVec3(state, NativeAbi.MovementState.UP),
                MovementSupport.values()[state.get(JAVA_INT, NativeAbi.MovementState.SUPPORT)]);
    }

    public static void writeSettings(MemorySegment settings, MotionScheduleConfig config) {
        settings.set(JAVA_INT, NativeAbi.MotionScheduleSettings.BRAKING, config.braking() ? 1 : 0);
        settings.set(JAVA_DOUBLE, NativeAbi.MotionScheduleSettings.START_SECONDS, config.startSeconds());
        settings.set(JAVA_FLOAT, NativeAbi.MotionScheduleSettings.TIME_STEP, config.timeStep());
        settings.set(JAVA_LONG, NativeAbi.MotionScheduleSettings.MAXIMUM_STEPS, config.maximumSteps());
        settings.set(JAVA_DOUBLE, NativeAbi.MotionScheduleSettings.GOAL_HOLD_SECONDS, config.goalHoldSeconds());
        NativeMemory.writeVec3(settings, NativeAbi.MotionScheduleSettings.CENTER_OFFSET, config.centerOffset());
    }

    public static MotionSchedule preview(
            NativeFunctions functions,
            MemorySegment engine,
            MemorySegment agent,
            MovementState state,
            MotionScheduleConfig config) {
        return preview(config, (arena, settings, points, capacity, count, terminal, steps, status) -> {
            var initial = NativeMemory.structure(arena, NativeMemory.MOVEMENT_STATE_SIZE);
            NativeMemory.writeMovementState(initial, state);
            functions.engineReservationTrajectory(
                    engine, agent, initial, settings, points, capacity, count, terminal, steps, status);
        });
    }

    public static MotionSchedule actionPreview(
            NativeFunctions functions, MemorySegment curve, float elapsed, MotionScheduleConfig config) {
        return preview(
                config,
                (arena, settings, points, capacity, count, terminal, steps, status) ->
                        functions.actionTrajectorySchedule(
                                curve, elapsed, settings, points, capacity, count, terminal, steps, status));
    }

    @FunctionalInterface
    private interface ScheduleCall {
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

    private static MotionSchedule preview(MotionScheduleConfig config, ScheduleCall call) {
        try (var arena = Arena.ofConfined()) {
            var settings = NativeMemory.structure(arena, NativeAbi.MotionScheduleSettings.SIZE);
            writeSettings(settings, config);
            var terminal = NativeMemory.structure(arena, NativeMemory.MOVEMENT_STATE_SIZE);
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

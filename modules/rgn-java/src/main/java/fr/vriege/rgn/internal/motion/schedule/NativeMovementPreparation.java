package fr.vriege.rgn.internal.motion.schedule;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.internal.calls.NativeFunctions;
import fr.vriege.rgn.internal.execution.NativeExecutionControl;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.framework.memory.NativeStructures;
import fr.vriege.rgn.internal.motion.constraints.NativeTrajectoryConstraint;
import fr.vriege.rgn.internal.motion.control.NativeControllerCodec;
import fr.vriege.rgn.navigation.coordination.MotionSchedule;
import fr.vriege.rgn.navigation.coordination.MotionScheduleConfig;
import fr.vriege.rgn.navigation.movement.MovementPredictionMode;
import fr.vriege.rgn.navigation.movement.MovementPreparationInfo;
import fr.vriege.rgn.navigation.movement.MovementPreparationStatus;
import fr.vriege.rgn.navigation.movement.MovementState;
import fr.vriege.rgn.navigation.movement.PreparedMovement;
import fr.vriege.rgn.navigation.query.PathResultStatus;
import fr.vriege.rgn.navigation.trajectory.TrajectorySegmentStatus;
import fr.vriege.rgn.runtime.ExecutionControl;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Optional;

/** Synchronous ABI transport only; selection, steps, admission and physics stay native. */
public final class NativeMovementPreparation {
    private NativeMovementPreparation() {}

    public static PreparedMovement prepare(
            NativeFunctions runtime,
            MemorySegment controller,
            MovementState initial,
            List<MovementPredictionMode> requested,
            MotionScheduleConfig config,
            ExecutionControl execution) {
        var modes = List.copyOf(requested);
        if (modes.isEmpty()) throw new IllegalArgumentException("explicit authorized modes required");
        return NativeExecutionControl.withControl(
                runtime,
                execution,
                controls -> NativeTrajectoryConstraint.checked(() -> {
                    try (var arena = Arena.ofConfined()) {
                        var settings = NativeStructures.structure(arena, NativeAbi.MovementPreparationSettings.SIZE);
                        var schedule = NativeStructures.structure(arena, NativeAbi.MotionScheduleSettings.SIZE);
                        NativeMotionSchedules.writeSettings(schedule, config);
                        var state = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
                        NativeControllerCodec.writeMovementState(state, initial);
                        var ids = arena.allocate(
                                Math.multiplyExact((long) modes.size(), JAVA_INT.byteSize()), JAVA_INT.byteAlignment());
                        for (int index = 0; index < modes.size(); ++index)
                            ids.set(
                                    JAVA_INT,
                                    (long) index * JAVA_INT.byteSize(),
                                    modes.get(index).nativeValue());
                        settings.set(ADDRESS, NativeAbi.MovementPreparationSettings.MODES, ids);
                        settings.set(JAVA_LONG, NativeAbi.MovementPreparationSettings.MODE_COUNT, modes.size());
                        settings.set(ADDRESS, NativeAbi.MovementPreparationSettings.SCHEDULE, schedule);
                        settings.set(ADDRESS, NativeAbi.MovementPreparationSettings.CONTROL, controls);
                        return new PreparedMovement(
                                runtime, runtime.movement().movementPrepare(controller, state, settings, arena));
                    }
                }));
    }

    public static MovementPreparationInfo info(NativeFunctions runtime, MemorySegment owner) {
        try (var arena = Arena.ofConfined()) {
            var info = NativeStructures.structure(arena, NativeAbi.MovementPreparationInfo.SIZE);
            runtime.movement().movementPreparationInfo(owner, info);
            return new MovementPreparationInfo(
                    MovementPreparationStatus.fromNative(info.get(JAVA_INT, NativeAbi.MovementPreparationInfo.STATUS)),
                    info.get(JAVA_INT, NativeAbi.MovementPreparationInfo.HAS_SELECTED_MODE) != 0
                            ? Optional.of(MovementPredictionMode.fromNative(
                                    info.get(JAVA_INT, NativeAbi.MovementPreparationInfo.SELECTED_MODE)))
                            : Optional.empty(),
                    info.get(JAVA_INT, NativeAbi.MovementPreparationInfo.HAS_REFUSAL) != 0
                            ? Optional.of(TrajectorySegmentStatus.fromNative(
                                    info.get(JAVA_INT, NativeAbi.MovementPreparationInfo.REFUSAL)))
                            : Optional.empty(),
                    info.get(JAVA_LONG, NativeAbi.MovementPreparationInfo.ATTEMPTS),
                    info.get(JAVA_LONG, NativeAbi.MovementPreparationInfo.PHYSICAL_STEPS),
                    info.get(JAVA_LONG, NativeAbi.MovementPreparationInfo.SEGMENT_QUERIES),
                    info.get(JAVA_LONG, NativeAbi.MovementPreparationInfo.FORECAST_STEPS),
                    info.get(JAVA_LONG, NativeAbi.MovementPreparationInfo.POINT_COUNT),
                    NativeMotionSchedules.readState(
                            info.asSlice(NativeAbi.MovementPreparationInfo.TERMINAL, NativeAbi.Size.MOVEMENT_STATE)));
        }
    }

    public static MotionSchedule forecast(NativeFunctions runtime, MemorySegment owner) {
        var info = info(runtime, owner);
        if (info.status() != MovementPreparationStatus.SUCCESS)
            throw new IllegalStateException("movement preparation refused: " + info.status());
        try (var arena = Arena.ofConfined()) {
            var points = arena.allocate(Math.multiplyExact(info.pointCount(), NativeAbi.TimedPoint.SIZE), 8);
            var count = arena.allocate(JAVA_LONG);
            runtime.movement().movementPreparationPoints(owner, points, info.pointCount(), count);
            return new MotionSchedule(
                    PathResultStatus.SUCCESS,
                    NativeTimedPoints.read(points, count.get(JAVA_LONG, 0)),
                    info.terminal(),
                    info.forecastSteps());
        }
    }
}

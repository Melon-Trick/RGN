package fr.vriege.beyondthestar.internal.coordination.formation;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.NavigationTransform;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.coordination.reservation.NativeReservation;
import fr.vriege.beyondthestar.internal.execution.NativeExecutionControl;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.internal.motion.constraints.NativeTrajectoryConstraint;
import fr.vriege.beyondthestar.internal.motion.control.NativeControllerCodec;
import fr.vriege.beyondthestar.internal.motion.profile.NativeAgentProfileCodec;
import fr.vriege.beyondthestar.internal.motion.schedule.NativeMotionSchedules;
import fr.vriege.beyondthestar.internal.motion.schedule.NativeTimedPoints;
import fr.vriege.beyondthestar.internal.motion.trajectory.NativeTrajectoryCodec;
import fr.vriege.beyondthestar.navigation.coordination.FormationShape;
import fr.vriege.beyondthestar.navigation.coordination.Reservations;
import fr.vriege.beyondthestar.navigation.movement.MovementCommand;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.navigation.movement.MovingFormationAgent;
import fr.vriege.beyondthestar.navigation.movement.MovingFormationConfig;
import fr.vriege.beyondthestar.navigation.movement.MovingFormationFailure;
import fr.vriege.beyondthestar.navigation.movement.MovingFormationProgram;
import fr.vriege.beyondthestar.navigation.movement.MovingFormationResult;
import fr.vriege.beyondthestar.navigation.movement.MovingFormationStep;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import fr.vriege.beyondthestar.runtime.ExecutionControl;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;

/** ABI transport only; measurement, synchronized dynamics and admission remain native. */
public final class NativeMovingFormation {
    private NativeMovingFormation() {}

    public static MovingFormationResult build(
            NativeFunctions functions,
            List<MovingFormationAgent> input,
            List<NavigationTransform> inputGuide,
            MovingFormationConfig config,
            Reservations table,
            long revision) {
        try (var program =
                prepare(functions, input, inputGuide, config, table, revision, ExecutionControl.defaults())) {
            return program.snapshot();
        }
    }

    public static MovingFormationProgram prepare(
            NativeFunctions functions,
            List<MovingFormationAgent> input,
            List<NavigationTransform> inputGuide,
            MovingFormationConfig config,
            Reservations table,
            long revision,
            ExecutionControl control) {
        if (config.smoothing().strategy() != null)
            throw new UnsupportedOperationException(
                    "moving formation custom knot callbacks require retained native transport");
        var agents = List.copyOf(input);
        var guide = List.copyOf(inputGuide);
        if (agents.isEmpty()
                || guide.isEmpty()
                || agents.size() > config.formation().maximumAgents()
                || guide.size() > config.maximumFrames())
            throw new IllegalArgumentException("invalid moving formation dimensions");
        var owners = new ArrayList<NativeResource>();
        for (var agent : agents) owners.add(agent.terrain());
        if (table != null) owners.add(table);
        return NativeExecutionControl.withControl(
                functions,
                control,
                nativeControl -> NativeResource.borrowAll(functions, owners, handles -> {
                    try (var arena = Arena.ofConfined()) {
                        var members = arena.allocate(
                                Math.multiplyExact((long) agents.size(), NativeAbi.MovingFormationAgent.SIZE), 8);
                        for (int i = 0; i < agents.size(); ++i) {
                            var source = agents.get(i);
                            var target = members.asSlice(
                                    (long) i * NativeAbi.MovingFormationAgent.SIZE,
                                    NativeAbi.MovingFormationAgent.SIZE);
                            var profile = NativeStructures.structure(arena, NativeAbi.Size.AGENT_PROFILE);
                            NativeAgentProfileCodec.writeAgentProfile(arena, profile, source.profile());
                            var state = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
                            NativeControllerCodec.writeMovementState(state, source.observed());
                            target.set(JAVA_LONG, NativeAbi.MovingFormationAgent.ID, source.id());
                            target.set(ADDRESS, NativeAbi.MovingFormationAgent.PROFILE, profile);
                            target.set(ADDRESS, NativeAbi.MovingFormationAgent.OBSERVED, state);
                            target.set(ADDRESS, NativeAbi.MovingFormationAgent.TERRAIN, handles.get(i));
                            target.set(
                                    JAVA_FLOAT,
                                    NativeAbi.MovingFormationAgent.CLEARANCE_RADIUS,
                                    source.clearanceRadius());
                            target.set(
                                    JAVA_FLOAT,
                                    NativeAbi.MovingFormationAgent.RESERVATION_RADIUS,
                                    source.reservationRadius());
                        }
                        var frames =
                                arena.allocate(Math.multiplyExact((long) guide.size(), NativeAbi.Transform.SIZE), 4);
                        for (int i = 0; i < guide.size(); ++i) {
                            var frame = guide.get(i);
                            NativeGeometry.writeTransform(
                                    frames,
                                    (long) i * NativeAbi.Transform.SIZE,
                                    frame.translation(),
                                    frame.forward(),
                                    frame.up());
                        }
                        var policy = writeSettings(arena, config);
                        policy.set(ADDRESS, NativeAbi.MovingFormationSettings.EXECUTION, nativeControl);
                        var offsets = arena.allocate(Math.multiplyExact((long) agents.size(), 12L), 4);
                        for (int i = 0; i < agents.size(); ++i)
                            NativeGeometry.writeVec3(
                                    offsets, (long) i * 12, agents.get(i).reservationOffset());
                        policy.set(ADDRESS, NativeAbi.MovingFormationSettings.RESERVATION_OFFSETS, offsets);
                        var out = arena.allocate(ADDRESS);
                        try {
                            NativeTrajectoryConstraint.checked(() -> {
                                functions
                                        .formation()
                                        .movingFormationBuild(
                                                policy,
                                                members,
                                                agents.size(),
                                                frames,
                                                guide.size(),
                                                table == null ? MemorySegment.NULL : handles.getLast(),
                                                revision,
                                                out);
                                return null;
                            });
                            var result = new MovingFormationProgram(functions, out.get(ADDRESS, 0));
                            out.set(ADDRESS, 0, MemorySegment.NULL);
                            return result;
                        } finally {
                            var result = out.get(ADDRESS, 0);
                            if (result.address() != 0) functions.formation().movingFormationDestroy(result);
                        }
                    }
                }));
    }

    public static MemorySegment writeSettings(Arena arena, MovingFormationConfig config) {
        var out = NativeStructures.structure(arena, NativeAbi.MovingFormationSettings.SIZE);
        out.set(JAVA_INT, NativeAbi.MovingFormationSettings.MODE, config.mode().nativeValue());
        out.set(
                ADDRESS,
                NativeAbi.MovingFormationSettings.FORMATION,
                NativeFormation.writeSettings(arena, config.formation()));
        var schedule = NativeStructures.structure(arena, NativeAbi.MotionScheduleSettings.SIZE);
        NativeMotionSchedules.writeSettings(schedule, config.schedule());
        out.set(ADDRESS, NativeAbi.MovingFormationSettings.SCHEDULE, schedule);
        out.set(JAVA_FLOAT, NativeAbi.MovingFormationSettings.MAXIMUM_PROBE_DISTANCE, config.maximumProbeDistance());
        out.set(JAVA_FLOAT, NativeAbi.MovingFormationSettings.PROBE_RESOLUTION, config.probeResolution());
        out.set(JAVA_FLOAT, NativeAbi.MovingFormationSettings.LOOK_AHEAD_DISTANCE, config.lookAheadDistance());
        out.set(JAVA_LONG, NativeAbi.MovingFormationSettings.MAXIMUM_FRAMES, config.maximumFrames());
        out.set(JAVA_LONG, NativeAbi.MovingFormationSettings.MAXIMUM_CHECKS, config.maximumChecks());
        out.set(
                JAVA_INT,
                NativeAbi.MovingFormationSettings.EXECUTION_MODE,
                config.executionMode().nativeValue());
        var fitting = NativeStructures.structure(arena, NativeAbi.Size.TRAJECTORY_CONFIG);
        NativeTrajectoryCodec.writeTrajectoryConfig(fitting, config.fitting());
        out.set(ADDRESS, NativeAbi.MovingFormationSettings.FITTING, fitting);
        var smoothing = arena.allocate(24, 4);
        NativeTrajectoryCodec.writeSmoothingConfig(smoothing, config.smoothing());
        out.set(ADDRESS, NativeAbi.MovingFormationSettings.SMOOTHING, smoothing);
        out.set(JAVA_LONG, NativeAbi.MovingFormationSettings.MAXIMUM_RETIMING_PASSES, config.maximumRetimingPasses());
        out.set(JAVA_FLOAT, NativeAbi.MovingFormationSettings.RETIMING_SCALE, config.retimingScale());
        return out;
    }

    public static MovingFormationResult snapshot(NativeFunctions functions, MemorySegment owner) {
        try (var arena = Arena.ofConfined()) {
            return read(functions, arena, owner);
        }
    }

    private static MovingFormationResult read(NativeFunctions functions, Arena arena, MemorySegment owner) {
        var info = NativeStructures.structure(arena, NativeAbi.MovingFormationInfo.SIZE);
        functions.formation().movingFormationInfo(owner, info);
        int frameCount = Math.toIntExact(info.get(JAVA_LONG, NativeAbi.MovingFormationInfo.FRAME_COUNT));
        int trackCount = Math.toIntExact(info.get(JAVA_LONG, NativeAbi.MovingFormationInfo.TRACK_COUNT));
        var frames = new ArrayList<MovingFormationResult.Frame>(frameCount);
        var tracks = new ArrayList<MovingFormationResult.Track>(trackCount);
        var nativeFrames = arena.allocate(
                Math.max(1, Math.multiplyExact((long) frameCount, NativeAbi.MovingFormationFrame.SIZE)), 8);
        functions.formation().movingFormationCopyFrames(owner, 0, frameCount, nativeFrames);
        for (int i = 0; i < frameCount; ++i) {
            var frame = nativeFrames.asSlice(
                    (long) i * NativeAbi.MovingFormationFrame.SIZE, NativeAbi.MovingFormationFrame.SIZE);
            frames.add(new MovingFormationResult.Frame(
                    new NavigationTransform(
                            NativeGeometry.readVec3(frame, NativeAbi.Transform.TRANSLATION),
                            NativeGeometry.readVec3(frame, NativeAbi.Transform.FORWARD),
                            NativeGeometry.readVec3(frame, NativeAbi.Transform.UP)),
                    frame.get(JAVA_FLOAT, NativeAbi.MovingFormationFrame.MEASURED_WIDTH),
                    frame.get(JAVA_FLOAT, NativeAbi.MovingFormationFrame.SELECTED_WIDTH),
                    FormationShape.fromNative(frame.get(JAVA_INT, NativeAbi.MovingFormationFrame.SHAPE)),
                    frame.get(JAVA_INT, NativeAbi.MovingFormationFrame.NARROWED) != 0,
                    frame.get(JAVA_LONG, NativeAbi.MovingFormationFrame.COLUMNS),
                    frame.get(JAVA_DOUBLE, NativeAbi.MovingFormationFrame.SECONDS)));
        }
        var nativeTracks = arena.allocate(
                Math.max(1, Math.multiplyExact((long) trackCount, NativeAbi.MovingFormationTrack.SIZE)), 8);
        functions.formation().movingFormationCopyTracks(owner, 0, trackCount, nativeTracks);
        var offsets = arena.allocate(Math.max(1L, Math.multiplyExact((long) trackCount, 12L)), 4);
        functions.formation().movingFormationCopyOffsets(owner, 0, trackCount, offsets);
        for (int i = 0; i < trackCount; ++i) {
            var track = nativeTracks.asSlice(
                    (long) i * NativeAbi.MovingFormationTrack.SIZE, NativeAbi.MovingFormationTrack.SIZE);
            int pointCount = Math.toIntExact(track.get(JAVA_LONG, NativeAbi.MovingFormationTrack.POINT_COUNT));
            var points =
                    arena.allocate(Math.max(1, Math.multiplyExact((long) pointCount, NativeAbi.TimedPoint.SIZE)), 8);
            functions.formation().movingFormationCopyPoints(owner, i, 0, pointCount, points);
            tracks.add(new MovingFormationResult.Track(
                    track.get(JAVA_LONG, NativeAbi.MovingFormationTrack.AGENT),
                    track.get(JAVA_FLOAT, NativeAbi.MovingFormationTrack.RADIUS),
                    NativeTimedPoints.read(points, pointCount),
                    NativeGeometry.readVec3(offsets, (long) i * 12)));
        }
        return new MovingFormationResult(
                PathResultStatus.values()[info.get(JAVA_INT, NativeAbi.MovingFormationInfo.STATUS)],
                MovingFormationFailure.values()[info.get(JAVA_INT, NativeAbi.MovingFormationInfo.FAILURE)],
                info.get(JAVA_LONG, NativeAbi.MovingFormationInfo.CHECKS),
                info.get(JAVA_LONG, NativeAbi.MovingFormationInfo.STEPS),
                info.get(JAVA_LONG, NativeAbi.MovingFormationInfo.LEGS),
                info.get(JAVA_LONG, NativeAbi.MovingFormationInfo.FAILED_AGENT),
                info.get(JAVA_LONG, NativeAbi.MovingFormationInfo.FAILED_FRAME),
                NativeReservation.readConflict(info.asSlice(NativeAbi.MovingFormationInfo.ADMISSION)),
                frames,
                tracks,
                new MovingFormationResult.Restoration(
                        info.get(JAVA_INT, NativeAbi.MovingFormationInfo.RESTORATION_ATTEMPTED) != 0,
                        PathResultStatus.values()[info.get(JAVA_INT, NativeAbi.MovingFormationInfo.RESTORATION_STATUS)],
                        MovingFormationFailure.values()[
                                info.get(JAVA_INT, NativeAbi.MovingFormationInfo.RESTORATION_FAILURE)]));
    }

    public record StepBuffers(
            MemorySegment info,
            MemorySegment statePointers,
            MemorySegment commandPointers,
            List<MemorySegment> states,
            List<MemorySegment> commands) {}

    public static StepBuffers stepBuffers(Arena arena, int count) {
        var info = NativeStructures.structure(arena, NativeAbi.MovingFormationStepInfo.SIZE);
        var statePointers = arena.allocate(Math.max(8, Math.multiplyExact((long) count, 8)), 8);
        var commandPointers = arena.allocate(Math.max(8, Math.multiplyExact((long) count, 8)), 8);
        var states = new ArrayList<MemorySegment>(count);
        var commands = new ArrayList<MemorySegment>(count);
        for (int i = 0; i < count; ++i) {
            var state = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
            var command = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_COMMAND);
            states.add(state);
            commands.add(command);
            statePointers.set(ADDRESS, (long) i * 8, state);
            commandPointers.set(ADDRESS, (long) i * 8, command);
        }
        return new StepBuffers(info, statePointers, commandPointers, states, commands);
    }

    public static MovingFormationStep readStep(StepBuffers buffers) {
        var info = buffers.info();
        int count = Math.toIntExact(info.get(JAVA_LONG, NativeAbi.MovingFormationStepInfo.OUTPUT_COUNT));
        if (count > buffers.states().size()) throw new IllegalStateException("native group output count");
        var states = new ArrayList<MovementState>(count);
        var commands = new ArrayList<MovementCommand>(count);
        for (int i = 0; i < count; ++i) {
            states.add(NativeMotionSchedules.readState(buffers.states().get(i)));
            commands.add(
                    NativeControllerCodec.readMovementCommand(buffers.commands().get(i), 0));
        }
        return new MovingFormationStep(
                PathResultStatus.values()[info.get(JAVA_INT, NativeAbi.MovingFormationStepInfo.STATUS)],
                MovingFormationFailure.values()[info.get(JAVA_INT, NativeAbi.MovingFormationStepInfo.FAILURE)],
                info.get(JAVA_LONG, NativeAbi.MovingFormationStepInfo.NEXT_POINT),
                info.get(JAVA_DOUBLE, NativeAbi.MovingFormationStepInfo.SECONDS),
                info.get(JAVA_INT, NativeAbi.MovingFormationStepInfo.COMPLETED) != 0,
                states,
                commands);
    }

    public static MovingFormationStep step(
            NativeFunctions functions,
            MovingFormationProgram program,
            long point,
            List<MovementState> input,
            Reservations table,
            long revision,
            ExecutionControl control) {
        if (point < 0) throw new IllegalArgumentException("negative timeline point");
        var observations = List.copyOf(input);
        var owners = new ArrayList<NativeResource>();
        owners.add(program);
        if (table != null) owners.add(table);
        return NativeExecutionControl.withControl(
                functions,
                control,
                execution -> NativeResource.borrowAll(functions, owners, handles -> {
                    try (var arena = Arena.ofConfined()) {
                        var source = arena.allocate(Math.max(8, Math.multiplyExact((long) observations.size(), 8)), 8);
                        for (int i = 0; i < observations.size(); ++i) {
                            var state = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
                            NativeControllerCodec.writeMovementState(state, observations.get(i));
                            source.set(ADDRESS, (long) i * 8, state);
                        }
                        var out = stepBuffers(arena, observations.size());
                        NativeTrajectoryConstraint.checked(() -> {
                            functions
                                    .formation()
                                    .movingFormationStep(
                                            handles.get(0),
                                            point,
                                            source,
                                            observations.size(),
                                            table == null ? MemorySegment.NULL : handles.get(1),
                                            revision,
                                            execution,
                                            out.info(),
                                            out.statePointers(),
                                            out.commandPointers());
                            return null;
                        });
                        return readStep(out);
                    }
                }));
    }
}

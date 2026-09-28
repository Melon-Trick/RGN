package fr.vriege.beyondthestar.internal;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.NavigationTransform;
import fr.vriege.beyondthestar.navigation.coordination.FormationShape;
import fr.vriege.beyondthestar.navigation.coordination.Reservations;
import fr.vriege.beyondthestar.navigation.movement.MovingFormationAgent;
import fr.vriege.beyondthestar.navigation.movement.MovingFormationConfig;
import fr.vriege.beyondthestar.navigation.movement.MovingFormationFailure;
import fr.vriege.beyondthestar.navigation.movement.MovingFormationResult;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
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
        return NativeResource.borrowAll(functions, owners, handles -> {
            try (var arena = Arena.ofConfined()) {
                var members = arena.allocate(
                        Math.multiplyExact((long) agents.size(), NativeAbi.MovingFormationAgent.SIZE), 8);
                for (int i = 0; i < agents.size(); ++i) {
                    var source = agents.get(i);
                    var target = members.asSlice(
                            (long) i * NativeAbi.MovingFormationAgent.SIZE, NativeAbi.MovingFormationAgent.SIZE);
                    var profile = NativeMemory.structure(arena, NativeMemory.AGENT_PROFILE_SIZE);
                    NativeMemory.writeAgentProfile(arena, profile, source.profile());
                    var state = NativeMemory.structure(arena, NativeMemory.MOVEMENT_STATE_SIZE);
                    NativeMemory.writeMovementState(state, source.observed());
                    target.set(JAVA_LONG, NativeAbi.MovingFormationAgent.ID, source.id());
                    target.set(ADDRESS, NativeAbi.MovingFormationAgent.PROFILE, profile);
                    target.set(ADDRESS, NativeAbi.MovingFormationAgent.OBSERVED, state);
                    target.set(ADDRESS, NativeAbi.MovingFormationAgent.TERRAIN, handles.get(i));
                    target.set(JAVA_FLOAT, NativeAbi.MovingFormationAgent.CLEARANCE_RADIUS, source.clearanceRadius());
                    target.set(
                            JAVA_FLOAT, NativeAbi.MovingFormationAgent.RESERVATION_RADIUS, source.reservationRadius());
                }
                var frames = arena.allocate(Math.multiplyExact((long) guide.size(), NativeAbi.Transform.SIZE), 4);
                for (int i = 0; i < guide.size(); ++i) {
                    var frame = guide.get(i);
                    NativeGeometry.writeTransform(
                            frames,
                            (long) i * NativeAbi.Transform.SIZE,
                            frame.translation(),
                            frame.forward(),
                            frame.up());
                }
                var out = arena.allocate(ADDRESS);
                try {
                    NativeTrajectoryConstraint.checked(() -> {
                        functions.movingFormationBuild(
                                writeSettings(arena, config),
                                members,
                                agents.size(),
                                frames,
                                guide.size(),
                                table == null ? MemorySegment.NULL : handles.getLast(),
                                revision,
                                out);
                        return null;
                    });
                    return read(functions, arena, out.get(ADDRESS, 0));
                } finally {
                    var result = out.get(ADDRESS, 0);
                    if (result.address() != 0) functions.movingFormationDestroy(result);
                }
            }
        });
    }

    private static MemorySegment writeSettings(Arena arena, MovingFormationConfig config) {
        var out = NativeMemory.structure(arena, NativeAbi.MovingFormationSettings.SIZE);
        out.set(JAVA_INT, NativeAbi.MovingFormationSettings.MODE, config.mode().nativeValue());
        out.set(
                ADDRESS,
                NativeAbi.MovingFormationSettings.FORMATION,
                NativeFormation.writeSettings(arena, config.formation()));
        var schedule = NativeMemory.structure(arena, NativeAbi.MotionScheduleSettings.SIZE);
        NativeMotionSchedules.writeSettings(schedule, config.schedule());
        out.set(ADDRESS, NativeAbi.MovingFormationSettings.SCHEDULE, schedule);
        out.set(JAVA_FLOAT, NativeAbi.MovingFormationSettings.MAXIMUM_PROBE_DISTANCE, config.maximumProbeDistance());
        out.set(JAVA_FLOAT, NativeAbi.MovingFormationSettings.PROBE_RESOLUTION, config.probeResolution());
        out.set(JAVA_FLOAT, NativeAbi.MovingFormationSettings.LOOK_AHEAD_DISTANCE, config.lookAheadDistance());
        out.set(JAVA_LONG, NativeAbi.MovingFormationSettings.MAXIMUM_FRAMES, config.maximumFrames());
        out.set(JAVA_LONG, NativeAbi.MovingFormationSettings.MAXIMUM_CHECKS, config.maximumChecks());
        return out;
    }

    private static MovingFormationResult read(NativeFunctions functions, Arena arena, MemorySegment owner) {
        var info = NativeMemory.structure(arena, NativeAbi.MovingFormationInfo.SIZE);
        functions.movingFormationInfo(owner, info);
        int frameCount = Math.toIntExact(info.get(JAVA_LONG, NativeAbi.MovingFormationInfo.FRAME_COUNT));
        int trackCount = Math.toIntExact(info.get(JAVA_LONG, NativeAbi.MovingFormationInfo.TRACK_COUNT));
        var frames = new ArrayList<MovingFormationResult.Frame>(frameCount);
        var tracks = new ArrayList<MovingFormationResult.Track>(trackCount);
        var nativeFrames = arena.allocate(
                Math.max(1, Math.multiplyExact((long) frameCount, NativeAbi.MovingFormationFrame.SIZE)), 8);
        functions.movingFormationCopyFrames(owner, 0, frameCount, nativeFrames);
        for (int i = 0; i < frameCount; ++i) {
            var frame = nativeFrames.asSlice(
                    (long) i * NativeAbi.MovingFormationFrame.SIZE, NativeAbi.MovingFormationFrame.SIZE);
            frames.add(new MovingFormationResult.Frame(
                    new NavigationTransform(
                            NativeMemory.readVec3(frame, NativeAbi.Transform.TRANSLATION),
                            NativeMemory.readVec3(frame, NativeAbi.Transform.FORWARD),
                            NativeMemory.readVec3(frame, NativeAbi.Transform.UP)),
                    frame.get(JAVA_FLOAT, NativeAbi.MovingFormationFrame.MEASURED_WIDTH),
                    frame.get(JAVA_FLOAT, NativeAbi.MovingFormationFrame.SELECTED_WIDTH),
                    FormationShape.fromNative(frame.get(JAVA_INT, NativeAbi.MovingFormationFrame.SHAPE)),
                    frame.get(JAVA_INT, NativeAbi.MovingFormationFrame.NARROWED) != 0,
                    frame.get(JAVA_LONG, NativeAbi.MovingFormationFrame.COLUMNS),
                    frame.get(JAVA_DOUBLE, NativeAbi.MovingFormationFrame.SECONDS)));
        }
        var nativeTracks = arena.allocate(
                Math.max(1, Math.multiplyExact((long) trackCount, NativeAbi.MovingFormationTrack.SIZE)), 8);
        functions.movingFormationCopyTracks(owner, 0, trackCount, nativeTracks);
        for (int i = 0; i < trackCount; ++i) {
            var track = nativeTracks.asSlice(
                    (long) i * NativeAbi.MovingFormationTrack.SIZE, NativeAbi.MovingFormationTrack.SIZE);
            int pointCount = Math.toIntExact(track.get(JAVA_LONG, NativeAbi.MovingFormationTrack.POINT_COUNT));
            var points =
                    arena.allocate(Math.max(1, Math.multiplyExact((long) pointCount, NativeAbi.TimedPoint.SIZE)), 8);
            functions.movingFormationCopyPoints(owner, i, 0, pointCount, points);
            tracks.add(new MovingFormationResult.Track(
                    track.get(JAVA_LONG, NativeAbi.MovingFormationTrack.AGENT),
                    track.get(JAVA_FLOAT, NativeAbi.MovingFormationTrack.RADIUS),
                    NativeTimedPoints.read(points, pointCount)));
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
                tracks);
    }
}

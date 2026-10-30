package fr.vriege.rgn.internal.motion.schedule;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.internal.calls.NativeFunctions;
import fr.vriege.rgn.internal.execution.NativeExecutionControl;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.framework.memory.NativeStructures;
import fr.vriege.rgn.internal.framework.ownership.NativeHandles;
import fr.vriege.rgn.internal.geometry.NativeGeometry;
import fr.vriege.rgn.internal.motion.constraints.NativeTrajectoryConstraint;
import fr.vriege.rgn.internal.motion.control.NativeControllerCodec;
import fr.vriege.rgn.navigation.coordination.ReservationConflict;
import fr.vriege.rgn.navigation.coordination.ReservationStatus;
import fr.vriege.rgn.navigation.coordination.Reservations;
import fr.vriege.rgn.navigation.movement.MovementContinuationInfo;
import fr.vriege.rgn.navigation.movement.MovementContinuationMember;
import fr.vriege.rgn.navigation.movement.MovementContinuationObservation;
import fr.vriege.rgn.navigation.movement.MovementContinuationResult;
import fr.vriege.rgn.navigation.movement.MovementContinuationStatus;
import fr.vriege.rgn.navigation.movement.MovementContinuationStep;
import fr.vriege.rgn.navigation.movement.ReservedMovementContinuation;
import fr.vriege.rgn.runtime.ExecutionControl;
import fr.vriege.rgn.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;

/** Transport only: all capture, execution, identity and rollback stay native. */
public final class NativeMovementContinuation {
    private NativeMovementContinuation() {}

    public static ReservedMovementContinuation capture(
            NativeFunctions runtime,
            Reservations table,
            long revision,
            List<MovementContinuationMember> requested,
            float step,
            ExecutionControl execution) {
        var members = List.copyOf(requested);
        var resources = new ArrayList<NativeResource>();
        resources.add(table);
        for (var member : members) if (member.controller() != null) resources.add(member.controller());
        return NativeResource.borrowAll(
                runtime,
                resources,
                handles -> NativeExecutionControl.withControl(
                        runtime,
                        execution,
                        control -> NativeTrajectoryConstraint.checked(() -> {
                            try (var arena = Arena.ofConfined()) {
                                var data = arena.allocate(
                                        Math.max(
                                                1,
                                                Math.multiplyExact(
                                                        (long) members.size(),
                                                        NativeAbi.MovementContinuationMember.SIZE)),
                                        8);
                                int handle = 1;
                                for (int i = 0; i < members.size(); ++i) {
                                    var member = members.get(i);
                                    var out = data.asSlice(
                                            (long) i * NativeAbi.MovementContinuationMember.SIZE,
                                            NativeAbi.MovementContinuationMember.SIZE);
                                    NativeStructures.initializeHeader(out, NativeAbi.MovementContinuationMember.SIZE);
                                    out.set(
                                            ADDRESS,
                                            NativeAbi.MovementContinuationMember.CONTROLLER,
                                            member.controller() == null ? MemorySegment.NULL : handles.get(handle++));
                                    out.set(
                                            JAVA_LONG,
                                            NativeAbi.MovementContinuationMember.IDENTITY,
                                            member.identity());
                                    out.set(
                                            JAVA_LONG,
                                            NativeAbi.MovementContinuationMember.INTENTION_REVISION,
                                            member.revision());
                                    out.set(JAVA_FLOAT, NativeAbi.MovementContinuationMember.RADIUS, member.radius());
                                    NativeGeometry.writeVec3(
                                            out,
                                            NativeAbi.MovementContinuationMember.CENTER_OFFSET,
                                            member.centerOffset());
                                    var state = out.asSlice(
                                            NativeAbi.MovementContinuationMember.INITIAL,
                                            NativeAbi.Size.MOVEMENT_STATE);
                                    NativeStructures.initializeHeader(state, NativeAbi.Size.MOVEMENT_STATE);
                                    NativeControllerCodec.writeMovementState(state, member.initial());
                                }
                                var result = runtime.movement()
                                        .movementContinuationCapture(
                                                handles.getFirst(),
                                                revision,
                                                data,
                                                members.size(),
                                                step,
                                                control,
                                                arena);
                                return NativeHandles.adopt(
                                        result,
                                        owner -> new ReservedMovementContinuation(runtime, owner),
                                        runtime.movement()::movementContinuationDestroy);
                            }
                        })));
    }

    private static MovementContinuationInfo readInfo(MemorySegment info) {
        var conflict = info.asSlice(NativeAbi.MovementContinuationInfo.RESERVATION, NativeAbi.ReservationConflict.SIZE);
        return new MovementContinuationInfo(
                MovementContinuationStatus.fromNative(info.get(JAVA_INT, NativeAbi.MovementContinuationInfo.STATUS)),
                info.get(JAVA_INT, NativeAbi.MovementContinuationInfo.ACTIVE) != 0,
                info.get(JAVA_LONG, NativeAbi.MovementContinuationInfo.IDENTITY),
                info.get(JAVA_LONG, NativeAbi.MovementContinuationInfo.MEMBERS),
                info.get(JAVA_LONG, NativeAbi.MovementContinuationInfo.CONTROLLED),
                info.get(JAVA_LONG, NativeAbi.MovementContinuationInfo.STEPS),
                info.get(JAVA_DOUBLE, NativeAbi.MovementContinuationInfo.NEXT_SECONDS),
                new ReservationConflict(
                        ReservationStatus.fromNative(conflict.get(JAVA_INT, NativeAbi.ReservationConflict.STATUS)),
                        conflict.get(JAVA_LONG, NativeAbi.ReservationConflict.OTHER_AGENT),
                        conflict.get(JAVA_DOUBLE, NativeAbi.ReservationConflict.SECONDS)));
    }

    public static MovementContinuationInfo info(NativeFunctions runtime, MemorySegment owner) {
        try (var arena = Arena.ofConfined()) {
            var result = NativeStructures.structure(arena, NativeAbi.MovementContinuationInfo.SIZE);
            runtime.movement().movementContinuationInfo(owner, result);
            return readInfo(result);
        }
    }

    public static MovementContinuationResult step(
            NativeFunctions runtime, MemorySegment owner, List<MovementContinuationObservation> requested) {
        var observations = List.copyOf(requested);
        return NativeTrajectoryConstraint.checked(() -> {
            try (var arena = Arena.ofConfined()) {
                var info = NativeStructures.structure(arena, NativeAbi.MovementContinuationInfo.SIZE);
                runtime.movement().movementContinuationInfo(owner, info);
                int count = Math.toIntExact(info.get(JAVA_LONG, NativeAbi.MovementContinuationInfo.MEMBERS));
                var input = arena.allocate(
                        Math.max(
                                1,
                                Math.multiplyExact(
                                        (long) observations.size(), NativeAbi.MovementContinuationObservation.SIZE)),
                        8);
                var output = arena.allocate(
                        Math.max(1, Math.multiplyExact((long) count, NativeAbi.MovementContinuationStep.SIZE)), 8);
                for (int i = 0; i < observations.size(); ++i) {
                    var value = observations.get(i);
                    var out = input.asSlice(
                            (long) i * NativeAbi.MovementContinuationObservation.SIZE,
                            NativeAbi.MovementContinuationObservation.SIZE);
                    NativeStructures.initializeHeader(out, NativeAbi.MovementContinuationObservation.SIZE);
                    out.set(JAVA_LONG, NativeAbi.MovementContinuationObservation.IDENTITY, value.identity());
                    out.set(JAVA_LONG, NativeAbi.MovementContinuationObservation.INTENTION_REVISION, value.revision());
                    var state =
                            out.asSlice(NativeAbi.MovementContinuationObservation.STATE, NativeAbi.Size.MOVEMENT_STATE);
                    NativeStructures.initializeHeader(state, NativeAbi.Size.MOVEMENT_STATE);
                    NativeControllerCodec.writeMovementState(state, value.state());
                }
                for (int i = 0; i < count; ++i)
                    NativeStructures.initializeHeader(
                            output.asSlice(
                                    (long) i * NativeAbi.MovementContinuationStep.SIZE,
                                    NativeAbi.MovementContinuationStep.SIZE),
                            NativeAbi.MovementContinuationStep.SIZE);
                runtime.movement().movementContinuationStep(owner, input, observations.size(), output, count, info);
                var result = readInfo(info);
                var values = new ArrayList<MovementContinuationStep>();
                if (result.status() == MovementContinuationStatus.SUCCESS)
                    for (int i = 0; i < count; ++i) {
                        var value = output.asSlice(
                                (long) i * NativeAbi.MovementContinuationStep.SIZE,
                                NativeAbi.MovementContinuationStep.SIZE);
                        values.add(new MovementContinuationStep(
                                value.get(JAVA_LONG, NativeAbi.MovementContinuationStep.IDENTITY),
                                value.get(JAVA_INT, NativeAbi.MovementContinuationStep.CONTROLLED) != 0,
                                value.get(JAVA_INT, NativeAbi.MovementContinuationStep.WAITING) != 0,
                                NativeControllerCodec.readMovementCommand(
                                        value, NativeAbi.MovementContinuationStep.MOVEMENT),
                                NativeMotionSchedules.readState(value.asSlice(
                                        NativeAbi.MovementContinuationStep.NEXT, NativeAbi.Size.MOVEMENT_STATE))));
                    }
                return new MovementContinuationResult(result, values);
            }
        });
    }
}

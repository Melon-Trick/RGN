package fr.vriege.rgn.internal.coordination.arrival;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.internal.calls.NativeFunctions;
import fr.vriege.rgn.internal.execution.NativeExecutionControl;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.framework.memory.NativeStructures;
import fr.vriege.rgn.internal.geometry.NativeGeometry;
import fr.vriege.rgn.navigation.coordination.arrival.ArrivalSubset;
import fr.vriege.rgn.navigation.coordination.arrival.RestedArrivalParticipant;
import fr.vriege.rgn.navigation.coordination.arrival.RestedArrivalResult;
import fr.vriege.rgn.navigation.coordination.arrival.RestedArrivalStatus;
import fr.vriege.rgn.runtime.ExecutionControl;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Objects;

/** Borrowed synchronous transport; all eligibility, geometry and admission stay native. */
public final class NativeRestedArrivals {
    private NativeRestedArrivals() {}

    public static RestedArrivalResult propose(
            NativeFunctions functions,
            List<RestedArrivalParticipant> input,
            long maximumParticipants,
            long maximumBytes,
            ExecutionControl control) {
        var participants = List.copyOf(input);
        Objects.requireNonNull(control);
        if (maximumParticipants < 0 || maximumBytes < 0)
            throw new IllegalArgumentException("rested arrival quotas must be unsigned");
        return NativeExecutionControl.withControl(functions, control, execution -> {
            try (var arena = Arena.ofConfined()) {
                var records = writeParticipants(arena, participants);
                long stride = NativeAbi.ArrivalLayoutResult.SIZE;
                var output = participants.isEmpty()
                        ? MemorySegment.NULL
                        : arena.allocate(
                                Math.multiplyExact((long) participants.size(), stride), JAVA_INT.byteAlignment());
                for (int i = 0; i < participants.size(); ++i)
                    NativeStructures.initializeHeader(output.asSlice(i * stride, stride), Math.toIntExact(stride));
                var info = NativeStructures.structure(arena, NativeAbi.RestedArrivalInfo.SIZE);
                functions
                        .arrivalLayout()
                        .rested(
                                records,
                                participants.size(),
                                NativeAbi.RestedArrivalParticipant.SIZE,
                                maximumParticipants,
                                maximumBytes,
                                execution,
                                output,
                                participants.size(),
                                info);
                var status = RestedArrivalStatus.fromNative(info.get(JAVA_INT, NativeAbi.RestedArrivalInfo.STATUS));
                var subsets = new LinkedHashMap<Integer, ArrivalSubset>();
                if (status == RestedArrivalStatus.SUCCESS)
                    for (int i = 0; i < participants.size(); ++i) {
                        var row = output.asSlice(i * stride, stride);
                        if (row.get(JAVA_INT, NativeAbi.ArrivalLayoutResult.HAS_SUBSET) != 0)
                            subsets.put(i, NativeArrivalLayout.readSubset(row));
                    }
                if (info.get(JAVA_LONG, NativeAbi.RestedArrivalInfo.PROPOSED) != subsets.size())
                    throw new IllegalStateException("native rested arrival proposal count differs");
                return new RestedArrivalResult(
                        status, subsets, info.get(JAVA_LONG, NativeAbi.RestedArrivalInfo.PEAK_BYTES));
            }
        });
    }

    private static MemorySegment writeParticipants(Arena arena, List<RestedArrivalParticipant> participants) {
        long stride = NativeAbi.RestedArrivalParticipant.SIZE;
        var records = participants.isEmpty()
                ? MemorySegment.NULL
                : arena.allocate(Math.multiplyExact((long) participants.size(), stride), JAVA_INT.byteAlignment());
        for (int i = 0; i < participants.size(); ++i) {
            var value = participants.get(i);
            var row = records.asSlice(i * stride, stride);
            NativeStructures.initializeHeader(row, Math.toIntExact(stride));
            NativeGeometry.writeVec3(row, NativeAbi.RestedArrivalParticipant.POSITION, value.position());
            NativeGeometry.writeVec3(row, NativeAbi.RestedArrivalParticipant.VELOCITY, value.velocity());
            NativeGeometry.writeVec3(row, NativeAbi.RestedArrivalParticipant.ACCELERATION, value.acceleration());
            NativeGeometry.writeVec3(
                    row,
                    NativeAbi.RestedArrivalParticipant.REQUESTED_GOAL,
                    value.requestedRegion().position());
            row.set(
                    JAVA_FLOAT,
                    NativeAbi.RestedArrivalParticipant.REQUESTED_TOLERANCE,
                    value.requestedRegion().tolerance());
            row.set(JAVA_FLOAT, NativeAbi.RestedArrivalParticipant.EXECUTION_TOLERANCE, value.executionTolerance());
            row.set(JAVA_INT, NativeAbi.RestedArrivalParticipant.PENDING, value.pending() ? 1 : 0);
            row.set(JAVA_INT, NativeAbi.RestedArrivalParticipant.ALLOW_RETARGET, value.allowRetarget() ? 1 : 0);
        }
        return records;
    }
}

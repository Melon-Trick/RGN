package fr.vriege.rgn.internal.coordination.arrival;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;

import fr.vriege.rgn.internal.calls.NativeFunctions;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.framework.memory.NativeStructures;
import fr.vriege.rgn.internal.geometry.NativeGeometry;
import fr.vriege.rgn.navigation.coordination.arrival.ArrivalLayoutAlgorithm;
import fr.vriege.rgn.navigation.coordination.arrival.ArrivalLayoutParticipant;
import fr.vriege.rgn.navigation.coordination.arrival.ArrivalLayoutResult;
import fr.vriege.rgn.navigation.coordination.arrival.ArrivalLayoutStatus;
import fr.vriege.rgn.navigation.coordination.arrival.ArrivalSubset;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Objects;
import java.util.Optional;

/** Borrowed native record transport; no layout algorithm is implemented in Java. */
public final class NativeArrivalLayout {
    private NativeArrivalLayout() {}

    public static ArrivalLayoutResult propose(
            NativeFunctions functions,
            ArrivalLayoutAlgorithm algorithm,
            List<ArrivalLayoutParticipant> input,
            long self,
            long option,
            long maximumOptions,
            float margin) {
        Objects.requireNonNull(algorithm);
        var participants = List.copyOf(input);
        if (self < 0 || option < 0 || maximumOptions < 0)
            throw new IllegalArgumentException("arrival indices and option count must be unsigned");
        try (var arena = Arena.ofConfined()) {
            long stride = NativeAbi.ArrivalLayoutParticipant.SIZE;
            var records = writeParticipants(arena, participants);
            var output = NativeStructures.structure(arena, Math.toIntExact(NativeAbi.ArrivalLayoutResult.SIZE));
            functions
                    .arrivalLayout()
                    .propose(
                            records,
                            participants.size(),
                            stride,
                            self,
                            algorithm.nativeValue(),
                            option,
                            maximumOptions,
                            margin,
                            output);
            var status = ArrivalLayoutStatus.fromNative(output.get(JAVA_INT, NativeAbi.ArrivalLayoutResult.STATUS));
            Optional<ArrivalSubset> subset = output.get(JAVA_INT, NativeAbi.ArrivalLayoutResult.HAS_SUBSET) == 0
                    ? Optional.empty()
                    : Optional.of(readSubset(output));
            return new ArrivalLayoutResult(status, subset);
        }
    }

    static MemorySegment writeParticipants(Arena arena, List<ArrivalLayoutParticipant> participants) {
        long stride = NativeAbi.ArrivalLayoutParticipant.SIZE;
        var records = participants.isEmpty()
                ? MemorySegment.NULL
                : arena.allocate(Math.multiplyExact((long) participants.size(), stride), JAVA_INT.byteAlignment());
        for (int i = 0; i < participants.size(); ++i) {
            var value = participants.get(i);
            var row = records.asSlice((long) i * stride, stride);
            NativeStructures.initializeHeader(row, Math.toIntExact(stride));
            NativeGeometry.writeVec3(row, NativeAbi.ArrivalLayoutParticipant.START, value.start());
            NativeGeometry.writeVec3(row, NativeAbi.ArrivalLayoutParticipant.GOAL, value.goal());
            NativeGeometry.writeVec3(row, NativeAbi.ArrivalLayoutParticipant.CENTER_OFFSET, value.centerOffset());
            row.set(JAVA_FLOAT, NativeAbi.ArrivalLayoutParticipant.RADIUS, value.radius());
            NativeGeometry.writeVec3(row, NativeAbi.ArrivalLayoutParticipant.UP, value.up());
            row.set(JAVA_FLOAT, NativeAbi.ArrivalLayoutParticipant.ARRIVAL_TOLERANCE, value.arrivalTolerance());
            row.set(JAVA_FLOAT, NativeAbi.ArrivalLayoutParticipant.WAYPOINT_TOLERANCE, value.waypointTolerance());
        }
        return records;
    }

    static ArrivalSubset readSubset(MemorySegment output) {
        return new ArrivalSubset(
                NativeGeometry.readVec3(output, NativeAbi.ArrivalLayoutResult.POSITION),
                output.get(JAVA_FLOAT, NativeAbi.ArrivalLayoutResult.TOLERANCE));
    }
}

package fr.vriege.rgn.internal.coordination.arrival;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.internal.calls.NativeFunctions;
import fr.vriege.rgn.internal.execution.NativeExecutionControl;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.framework.memory.NativeStructures;
import fr.vriege.rgn.navigation.coordination.arrival.ArrivalLayoutParticipant;
import fr.vriege.rgn.navigation.coordination.arrival.ArrivalPlacementAlgorithm;
import fr.vriege.rgn.navigation.coordination.arrival.ArrivalPlacementResult;
import fr.vriege.rgn.navigation.coordination.arrival.ArrivalSubset;
import fr.vriege.rgn.navigation.query.PathResultStatus;
import fr.vriege.rgn.runtime.ExecutionControl;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.Objects;

/** Synchronous borrowed transport. Layout, assignment, admission and cancellation stay native. */
public final class NativeArrivalPlacement {
    private NativeArrivalPlacement() {}

    public static ArrivalPlacementResult prepare(
            NativeFunctions functions,
            ArrivalPlacementAlgorithm algorithm,
            List<ArrivalLayoutParticipant> input,
            long option,
            long maximumOptions,
            float margin,
            long maximumBytes,
            ExecutionControl control) {
        Objects.requireNonNull(algorithm);
        Objects.requireNonNull(control);
        var participants = List.copyOf(input);
        if (option < 0 || maximumOptions < 0 || maximumBytes < 0)
            throw new IllegalArgumentException("arrival controls must be unsigned");
        return NativeExecutionControl.withControl(functions, control, execution -> {
            try (var arena = Arena.ofConfined()) {
                var records = NativeArrivalLayout.writeParticipants(arena, participants);
                long stride = NativeAbi.ArrivalLayoutResult.SIZE;
                var subsets = participants.isEmpty()
                        ? MemorySegment.NULL
                        : arena.allocate(
                                Math.multiplyExact((long) participants.size(), stride), JAVA_INT.byteAlignment());
                for (int i = 0; i < participants.size(); ++i)
                    NativeStructures.initializeHeader(subsets.asSlice(i * stride, stride), Math.toIntExact(stride));
                var info = NativeStructures.structure(arena, NativeAbi.ArrivalPlacementInfo.SIZE);
                functions
                        .arrivalLayout()
                        .prepare(
                                records,
                                participants.size(),
                                NativeAbi.ArrivalLayoutParticipant.SIZE,
                                algorithm.nativeValue(),
                                option,
                                maximumOptions,
                                margin,
                                maximumBytes,
                                execution,
                                subsets,
                                participants.size(),
                                info);
                var status = PathResultStatus.values()[info.get(JAVA_INT, NativeAbi.ArrivalPlacementInfo.STATUS)];
                var values = new ArrayList<ArrivalSubset>();
                if (status == PathResultStatus.SUCCESS)
                    for (int i = 0; i < participants.size(); ++i)
                        values.add(NativeArrivalLayout.readSubset(subsets.asSlice(i * stride, stride)));
                return new ArrivalPlacementResult(
                        status, values, info.get(JAVA_LONG, NativeAbi.ArrivalPlacementInfo.PEAK_BYTES));
            }
        });
    }
}

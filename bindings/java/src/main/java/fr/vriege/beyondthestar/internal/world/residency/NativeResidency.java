package fr.vriege.beyondthestar.internal.world.residency;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;

import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.navigation.world.ResidencyConfig;
import fr.vriege.beyondthestar.navigation.world.ResidencyHint;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.function.Consumer;

/** Shared native policy and hint marshalling. */
public final class NativeResidency {
    private NativeResidency() {}

    public static void configure(ResidencyConfig value, Consumer<MemorySegment> operation) {
        try (var arena = Arena.ofConfined()) {
            var data = NativeStructures.structure(arena, NativeAbi.NavigationResidencySettings.SIZE);
            data.set(JAVA_FLOAT, NativeAbi.NavigationResidencySettings.PREDICTION_SECONDS, value.predictionSeconds());
            data.set(JAVA_FLOAT, NativeAbi.NavigationResidencySettings.RETENTION_DISTANCE, value.retentionDistance());
            data.set(JAVA_FLOAT, NativeAbi.NavigationResidencySettings.REBUILD_COST_WEIGHT, value.rebuildCostWeight());
            data.set(
                    JAVA_INT,
                    NativeAbi.NavigationResidencySettings.EVICT_UNDER_PRESSURE,
                    (value.evictUnderPressure() ? 1 : 0));
            operation.accept(data);
        }
    }

    public static void hint(ResidencyHint value, Consumer<MemorySegment> operation) {
        try (var arena = Arena.ofConfined()) {
            var data = NativeStructures.structure(arena, NativeAbi.NavigationResidencyHint.SIZE);
            data.set(JAVA_FLOAT, NativeAbi.NavigationResidencyHint.REBUILD_COST_MS, value.rebuildCostMs());
            data.set(JAVA_INT, NativeAbi.NavigationResidencyHint.PINNED, (value.pinned() ? 1 : 0));
            operation.accept(data);
        }
    }
}

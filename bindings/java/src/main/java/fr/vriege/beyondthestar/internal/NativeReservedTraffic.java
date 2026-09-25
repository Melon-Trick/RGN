package fr.vriege.beyondthestar.internal;

import fr.vriege.beyondthestar.navigation.coordination.ReservationRecoveryConfig;
import fr.vriege.beyondthestar.navigation.coordination.ReservedTrafficResult;
import fr.vriege.beyondthestar.navigation.engine.TrafficConfig;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

/** Bounded collective comparison and atomic publication; never retries a mutation. */
public final class NativeReservedTraffic {
    private NativeReservedTraffic() {}

    public static ReservedTrafficResult reconsider(
            NativeFunctions functions,
            MemorySegment engine,
            MemorySegment table,
            NativeReservationRecovery.Observations observations,
            int count,
            TrafficConfig traffic,
            ReservationRecoveryConfig recovery) {
        try (var arena = Arena.ofConfined()) {
            var current = NativeReservationRecovery.allocate(arena, count, recovery);
            var candidate = NativeReservationRecovery.allocate(arena, count, recovery);
            var info = NativeMemory.structure(arena, NativeAbi.TrafficInfo.SIZE);
            functions.engineReconsiderReservations(
                    observations.models(),
                    engine,
                    table,
                    observations.storage(),
                    count,
                    NativeTraffic.write(arena, traffic),
                    current.settings(),
                    NativeReservationRecovery.descriptor(arena, current, count),
                    NativeReservationRecovery.descriptor(arena, candidate, count),
                    info);
            return new ReservedTrafficResult(
                    NativeTraffic.read(info),
                    NativeReservationRecovery.read(current, count),
                    NativeReservationRecovery.read(candidate, count));
        }
    }
}

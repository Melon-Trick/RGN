package fr.vriege.beyondthestar.internal.coordination.traffic;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.coordination.playback.NativePlaybackSchedule;
import fr.vriege.beyondthestar.internal.coordination.reservation.NativeReservationCbs;
import fr.vriege.beyondthestar.internal.coordination.reservation.NativeReservationRecovery;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.navigation.coordination.ReservationRecoveryConfig;
import fr.vriege.beyondthestar.navigation.coordination.ReservedTrafficResult;
import fr.vriege.beyondthestar.navigation.engine.TrafficConfig;
import fr.vriege.beyondthestar.navigation.engine.actions.ActionPredictor;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Objects;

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
            ReservationRecoveryConfig recovery,
            List<ActionPredictor> predictors) {
        return NativePlaybackSchedule.withPredictors(functions, predictors, (arena, callbacks, contexts) -> {
            var current = NativeReservationRecovery.allocate(arena, count, recovery);
            var candidate = NativeReservationRecovery.allocate(arena, count, recovery);
            var info = NativeStructures.structure(arena, NativeAbi.TrafficInfo.SIZE);
            return NativeReservationCbs.borrow(
                    functions,
                    recovery,
                    () -> {
                        if (predictors.stream().anyMatch(Objects::nonNull))
                            functions
                                    .enginePlayback()
                                    .engineTrafficPlayback(
                                            engine,
                                            table,
                                            observations.storage(),
                                            count,
                                            callbacks,
                                            contexts,
                                            NativeTraffic.write(arena, traffic),
                                            current.settings(),
                                            NativeReservationRecovery.descriptor(arena, current, count),
                                            NativeReservationRecovery.descriptor(arena, candidate, count),
                                            info);
                        else
                            functions
                                    .engineCoordination()
                                    .engineReconsiderReservations(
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
                    },
                    current,
                    candidate);
        });
    }
}

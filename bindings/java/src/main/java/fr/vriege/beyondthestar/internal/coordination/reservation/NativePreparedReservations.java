package fr.vriege.beyondthestar.internal.coordination.reservation;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.motion.control.NativeControllerCodec;
import fr.vriege.beyondthestar.internal.motion.schedule.NativeTimedPoints;
import fr.vriege.beyondthestar.navigation.coordination.PreparedReservation;
import fr.vriege.beyondthestar.navigation.coordination.ReservationRecovery;
import fr.vriege.beyondthestar.navigation.coordination.ReservationRecoveryConfig;
import fr.vriege.beyondthestar.navigation.coordination.Reservations;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;

/** Transport for immutable forecasts; admission and priority search remain native. */
public final class NativePreparedReservations {
    private NativePreparedReservations() {}

    public static ReservationRecovery publish(
            NativeFunctions functions,
            Reservations owner,
            List<PreparedReservation> input,
            ReservationRecoveryConfig config) {
        return admit(functions, owner, input, config, false);
    }

    public static ReservationRecovery previewCbs(
            NativeFunctions functions,
            Reservations owner,
            List<PreparedReservation> input,
            ReservationRecoveryConfig config) {
        return admit(functions, owner, input, config, true);
    }

    private static ReservationRecovery admit(
            NativeFunctions functions,
            Reservations owner,
            List<PreparedReservation> input,
            ReservationRecoveryConfig config,
            boolean preview) {
        var forecasts = List.copyOf(input);
        return NativeResource.borrowAll(functions, List.of(owner), handles -> {
            try (var arena = Arena.ofConfined()) {
                var agents = write(arena, owner, forecasts, config);
                int count = forecasts.size();
                var buffers = NativeReservationRecovery.allocate(arena, count, config);
                return NativeReservationCbs.borrow(
                        functions,
                        config,
                        () -> {
                            if (preview)
                                functions
                                        .reservation()
                                        .reservationsPreviewCbs(
                                                handles.getFirst(),
                                                agents,
                                                count,
                                                buffers.settings(),
                                                NativeReservationRecovery.descriptor(arena, buffers, count));
                            else
                                functions
                                        .reservation()
                                        .reservationsPublishPrepared(
                                                handles.getFirst(),
                                                agents,
                                                count,
                                                buffers.settings(),
                                                NativeReservationRecovery.descriptor(arena, buffers, count));
                            return NativeReservationRecovery.read(buffers, count);
                        },
                        buffers);
            }
        });
    }

    public static MemorySegment write(
            Arena arena, Reservations owner, List<PreparedReservation> input, ReservationRecoveryConfig config) {
        return write(arena, owner, input, config, config.maximumAgents());
    }

    public static MemorySegment writeCatalogRoutes(
            Arena arena, Reservations owner, List<PreparedReservation> input, ReservationRecoveryConfig config) {
        return write(arena, owner, input, config, config.maximumPoints() / 2);
    }

    private static MemorySegment write(
            Arena arena,
            Reservations owner,
            List<PreparedReservation> input,
            ReservationRecoveryConfig config,
            long maximumForecasts) {
        var forecasts = List.copyOf(input);
        if (forecasts.isEmpty() || forecasts.size() > maximumForecasts)
            throw new IllegalArgumentException("invalid prepared group size");
        long total = 0;
        for (var forecast : forecasts) {
            if (forecast.execution().table() != owner)
                throw new IllegalArgumentException("forecast belongs to another table");
            total = Math.addExact(total, forecast.schedule().points().size());
            if (total > config.maximumPoints() || forecast.schedule().steps() > config.maximumSteps())
                throw new IllegalArgumentException("prepared forecast exceeds configured budget");
        }
        var agents = arena.allocate(Math.multiplyExact((long) forecasts.size(), NativeAbi.PreparedReservation.SIZE), 8);
        for (int i = 0; i < forecasts.size(); ++i) {
            var forecast = forecasts.get(i);
            var agent =
                    agents.asSlice((long) i * NativeAbi.PreparedReservation.SIZE, NativeAbi.PreparedReservation.SIZE);
            NativeReservation.writeBody(agent.asSlice(NativeAbi.PreparedReservation.BODY), forecast.execution());
            var observed = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
            NativeControllerCodec.writeMovementState(observed, forecast.observed());
            var schedule = arena.allocate(NativeAbi.ReservationRecoverySchedule.SIZE, 8);
            schedule.set(
                    JAVA_LONG,
                    NativeAbi.ReservationRecoverySchedule.POINT_COUNT,
                    forecast.schedule().points().size());
            schedule.set(
                    JAVA_LONG,
                    NativeAbi.ReservationRecoverySchedule.STEPS,
                    forecast.schedule().steps());
            var terminal = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
            NativeControllerCodec.writeMovementState(
                    terminal, forecast.schedule().terminal());
            schedule.asSlice(NativeAbi.ReservationRecoverySchedule.TERMINAL, NativeAbi.Size.MOVEMENT_STATE)
                    .copyFrom(terminal);
            agent.set(ADDRESS, NativeAbi.PreparedReservation.OBSERVED, observed);
            agent.set(ADDRESS, NativeAbi.PreparedReservation.SCHEDULE, schedule);
            agent.set(
                    ADDRESS,
                    NativeAbi.PreparedReservation.POINTS,
                    NativeTimedPoints.write(arena, forecast.schedule().points()));
            agent.set(
                    JAVA_LONG,
                    NativeAbi.PreparedReservation.POINT_COUNT,
                    forecast.schedule().points().size());
            agent.set(JAVA_INT, NativeAbi.PreparedReservation.CAN_WAIT, forecast.canWait() ? 1 : 0);
        }
        return agents;
    }
}

package fr.vriege.beyondthestar.internal.coordination.reservation;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.motion.schedule.NativeMotionSchedules;
import fr.vriege.beyondthestar.internal.motion.schedule.NativeTimedPoints;
import fr.vriege.beyondthestar.navigation.coordination.MotionSchedule;
import fr.vriege.beyondthestar.navigation.coordination.ReservationConflict;
import fr.vriege.beyondthestar.navigation.coordination.ReservationRecovery;
import fr.vriege.beyondthestar.navigation.coordination.ReservationRecoveryConfig;
import fr.vriege.beyondthestar.navigation.coordination.ReservationStatus;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;

/** Bounded transport for a single atomic group replacement; never retries mutation. */
public final class NativeReservationRecovery {
    private NativeReservationRecovery() {}

    public static ReservationRecovery recover(
            NativeFunctions functions,
            MemorySegment engine,
            MemorySegment table,
            NativeReservationRecovery.Observations observations,
            int count,
            ReservationRecoveryConfig config,
            boolean replan,
            MemorySegment destinations) {
        try (var arena = Arena.ofConfined()) {
            var buffers = allocate(arena, count, config);
            var settings = buffers.settings();
            var schedules = buffers.schedules();
            var points = buffers.points();
            var info = buffers.info();
            return NativeReservationCbs.borrow(
                    functions,
                    config,
                    () -> {
                        if (!destinations.equals(MemorySegment.NULL)) {
                            functions
                                    .engineCoordination()
                                    .engineNavigateReservations(
                                            observations.models(),
                                            engine,
                                            table,
                                            observations.storage(),
                                            count,
                                            destinations,
                                            settings,
                                            schedules,
                                            count,
                                            points,
                                            config.maximumPoints(),
                                            info);
                        } else if (replan) {
                            functions
                                    .engineCoordination()
                                    .engineReplanReservations(
                                            observations.models(),
                                            engine,
                                            table,
                                            observations.storage(),
                                            count,
                                            settings,
                                            schedules,
                                            count,
                                            points,
                                            config.maximumPoints(),
                                            info);
                        } else {
                            functions
                                    .engineCoordination()
                                    .engineRecoverReservations(
                                            observations.models(),
                                            engine,
                                            table,
                                            observations.storage(),
                                            count,
                                            settings,
                                            schedules,
                                            count,
                                            points,
                                            config.maximumPoints(),
                                            info);
                        }
                        return read(buffers, count);
                    },
                    buffers);
        }
    }

    public record Observations(MemorySegment storage, boolean models) {}

    public record Buffers(
            MemorySegment settings,
            MemorySegment schedules,
            MemorySegment points,
            MemorySegment info,
            MemorySegment cbsSettings) {}

    public static Buffers allocate(Arena arena, int count, ReservationRecoveryConfig config) {
        var settings = NativeStructures.structure(arena, NativeAbi.ReservationRecoverySettings.SIZE);
        settings.set(JAVA_INT, NativeAbi.ReservationRecoverySettings.BRAKING, config.braking() ? 1 : 0);
        settings.set(JAVA_INT, NativeAbi.ReservationRecoverySettings.DELAY_DEPARTURE, config.delayDeparture() ? 1 : 0);
        settings.set(JAVA_FLOAT, NativeAbi.ReservationRecoverySettings.TIME_STEP, config.timeStep());
        settings.set(JAVA_FLOAT, NativeAbi.ReservationRecoverySettings.TRACKING_MARGIN, config.trackingMargin());
        settings.set(JAVA_LONG, NativeAbi.ReservationRecoverySettings.MAXIMUM_STEPS, config.maximumSteps());
        settings.set(JAVA_DOUBLE, NativeAbi.ReservationRecoverySettings.GOAL_HOLD_SECONDS, config.goalHoldSeconds());
        settings.set(JAVA_LONG, NativeAbi.ReservationRecoverySettings.MAXIMUM_AGENTS, config.maximumAgents());
        settings.set(JAVA_LONG, NativeAbi.ReservationRecoverySettings.MAXIMUM_POINTS, config.maximumPoints());
        settings.set(
                JAVA_LONG,
                NativeAbi.ReservationRecoverySettings.MAXIMUM_PRIORITY_ORDERS,
                config.maximumPriorityOrders());
        settings.set(
                JAVA_INT,
                NativeAbi.ReservationRecoverySettings.ALGORITHM,
                config.algorithm().ordinal());
        var cbsSettings = NativeReservationCbs.write(arena, config.cbsSettings());
        settings.set(ADDRESS, NativeAbi.ReservationRecoverySettings.CBS_SETTINGS, cbsSettings);
        var schedules = arena.allocate(Math.multiplyExact((long) count, NativeAbi.ReservationRecoverySchedule.SIZE), 8);
        var points = arena.allocate(Math.multiplyExact(config.maximumPoints(), NativeAbi.TimedPoint.SIZE), 8);
        var info = NativeStructures.structure(arena, NativeAbi.ReservationRecoveryInfo.SIZE);
        return new Buffers(settings, schedules, points, info, cbsSettings);
    }

    public static MemorySegment descriptor(Arena arena, Buffers buffers, int count) {
        var output = NativeStructures.structure(arena, NativeAbi.ReservationRecoveryBuffer.SIZE);
        output.set(ADDRESS, NativeAbi.ReservationRecoveryBuffer.SCHEDULES, buffers.schedules());
        output.set(JAVA_LONG, NativeAbi.ReservationRecoveryBuffer.SCHEDULE_CAPACITY, count);
        output.set(ADDRESS, NativeAbi.ReservationRecoveryBuffer.POINTS, buffers.points());
        output.set(
                JAVA_LONG,
                NativeAbi.ReservationRecoveryBuffer.POINT_CAPACITY,
                buffers.points().byteSize() / NativeAbi.TimedPoint.SIZE);
        output.set(ADDRESS, NativeAbi.ReservationRecoveryBuffer.INFO, buffers.info());
        return output;
    }

    public static ReservationRecovery read(Buffers buffers, int count) {
        var info = buffers.info();
        var schedules = buffers.schedules();
        var points = buffers.points();
        int size = Math.toIntExact(info.get(JAVA_LONG, NativeAbi.ReservationRecoveryInfo.SCHEDULE_COUNT));
        if (size < 0 || size > count) throw new IllegalStateException("invalid native recovery schedule count");
        var result = new ArrayList<MotionSchedule>(size);
        for (int i = 0; i < size; ++i) {
            var schedule = schedules.asSlice(
                    (long) i * NativeAbi.ReservationRecoverySchedule.SIZE, NativeAbi.ReservationRecoverySchedule.SIZE);
            long offset = schedule.get(JAVA_LONG, NativeAbi.ReservationRecoverySchedule.POINT_OFFSET);
            long pointCount = schedule.get(JAVA_LONG, NativeAbi.ReservationRecoverySchedule.POINT_COUNT);
            result.add(new MotionSchedule(
                    PathResultStatus.SUCCESS,
                    NativeTimedPoints.read(
                            points.asSlice(Math.multiplyExact(offset, NativeAbi.TimedPoint.SIZE)), pointCount),
                    NativeMotionSchedules.readState(schedule.asSlice(NativeAbi.ReservationRecoverySchedule.TERMINAL)),
                    schedule.get(JAVA_LONG, NativeAbi.ReservationRecoverySchedule.STEPS)));
        }
        return new ReservationRecovery(
                PathResultStatus.values()[info.get(JAVA_INT, NativeAbi.ReservationRecoveryInfo.PATH_STATUS)],
                new ReservationConflict(
                        ReservationStatus.values()[
                                info.get(JAVA_INT, NativeAbi.ReservationRecoveryInfo.RESERVATION_STATUS)],
                        info.get(JAVA_LONG, NativeAbi.ReservationRecoveryInfo.OTHER_AGENT),
                        info.get(JAVA_DOUBLE, NativeAbi.ReservationRecoveryInfo.CONFLICT_SECONDS)),
                info.get(JAVA_LONG, NativeAbi.ReservationRecoveryInfo.FAILED_AGENT),
                result);
    }
}

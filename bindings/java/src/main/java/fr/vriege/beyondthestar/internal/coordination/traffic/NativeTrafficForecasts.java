package fr.vriege.beyondthestar.internal.coordination.traffic;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.execution.NativeExecutionControl;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.internal.motion.control.NativeControllerCodec;
import fr.vriege.beyondthestar.internal.motion.schedule.NativeTimedPoints;
import fr.vriege.beyondthestar.navigation.engine.TrafficConfig;
import fr.vriege.beyondthestar.navigation.engine.TrafficForecast;
import fr.vriege.beyondthestar.navigation.engine.TrafficResult;
import fr.vriege.beyondthestar.runtime.ExecutionControl;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

/** Transport only; all scoring, validation, cancellation and gain rules remain native. */
public final class NativeTrafficForecasts {
    private NativeTrafficForecasts() {}

    public static TrafficResult compare(
            NativeFunctions functions,
            MemorySegment policy,
            TrafficForecast current,
            TrafficForecast candidate,
            TrafficConfig settings,
            ExecutionControl execution) {
        return NativeExecutionControl.withControl(functions, execution, control -> {
            try (var arena = Arena.ofConfined()) {
                var info = NativeStructures.structure(arena, NativeAbi.TrafficInfo.SIZE);
                functions
                        .congestion()
                        .trafficCompareForecasts(
                                write(arena, current, settings),
                                write(arena, candidate, settings),
                                policy,
                                NativeTraffic.write(arena, settings),
                                control,
                                info);
                return NativeTraffic.read(info);
            }
        });
    }

    private static MemorySegment write(Arena arena, TrafficForecast input, TrafficConfig settings) {
        var forecast = input.schedule();
        if (forecast.steps() > settings.maximumForecastSteps()
                || forecast.points().size() > settings.maximumForecastSteps() + 2)
            throw new IllegalArgumentException("traffic forecast exceeds configured work budget");
        var descriptor = NativeStructures.structure(arena, NativeAbi.TrafficForecast.SIZE);
        var schedule = arena.allocate(NativeAbi.ReservationRecoverySchedule.SIZE, 8);
        schedule.set(
                JAVA_LONG,
                NativeAbi.ReservationRecoverySchedule.POINT_COUNT,
                forecast.points().size());
        schedule.set(JAVA_LONG, NativeAbi.ReservationRecoverySchedule.STEPS, forecast.steps());
        var terminal = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
        NativeControllerCodec.writeMovementState(terminal, forecast.terminal());
        schedule.asSlice(NativeAbi.ReservationRecoverySchedule.TERMINAL, NativeAbi.Size.MOVEMENT_STATE)
                .copyFrom(terminal);
        descriptor.set(
                JAVA_INT,
                NativeAbi.TrafficForecast.PATH_STATUS,
                forecast.status().ordinal());
        descriptor.set(ADDRESS, NativeAbi.TrafficForecast.SCHEDULE, schedule);
        descriptor.set(ADDRESS, NativeAbi.TrafficForecast.POINTS, NativeTimedPoints.write(arena, forecast.points()));
        descriptor.set(
                JAVA_LONG,
                NativeAbi.TrafficForecast.POINT_COUNT,
                forecast.points().size());
        descriptor.set(ADDRESS, NativeAbi.TrafficForecast.STAMPS, NativePreparedTraffic.stamps(arena, input.stamps()));
        descriptor.set(
                JAVA_LONG, NativeAbi.TrafficForecast.STAMP_COUNT, input.stamps().size());
        descriptor.set(JAVA_FLOAT, NativeAbi.TrafficForecast.MAXIMUM_SPEED, input.maximumSpeed());
        NativeGeometry.writeVec3(descriptor, NativeAbi.TrafficForecast.DESTINATION, input.destination());
        return descriptor;
    }
}

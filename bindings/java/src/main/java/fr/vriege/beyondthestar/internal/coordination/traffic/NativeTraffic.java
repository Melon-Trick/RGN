package fr.vriege.beyondthestar.internal.coordination.traffic;

import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.navigation.engine.TrafficConfig;
import fr.vriege.beyondthestar.navigation.engine.TrafficDecision;
import fr.vriege.beyondthestar.navigation.engine.TrafficResult;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

/** Traffic configuration and diagnostic transport. */
public final class NativeTraffic {
    private NativeTraffic() {}

    public static MemorySegment write(Arena arena, TrafficConfig config) {
        var result = NativeStructures.structure(arena, NativeAbi.TrafficSettings.SIZE);
        result.set(JAVA_INT, NativeAbi.TrafficSettings.ENABLED, config.enabled() ? 1 : 0);
        result.set(JAVA_DOUBLE, NativeAbi.TrafficSettings.INTERVAL_SECONDS, config.intervalSeconds());
        result.set(JAVA_DOUBLE, NativeAbi.TrafficSettings.COOLDOWN_SECONDS, config.cooldownSeconds());
        result.set(JAVA_DOUBLE, NativeAbi.TrafficSettings.MINIMUM_GAIN_SECONDS, config.minimumGainSeconds());
        result.set(JAVA_DOUBLE, NativeAbi.TrafficSettings.MINIMUM_GAIN_RATIO, config.minimumGainRatio());
        result.set(JAVA_FLOAT, NativeAbi.TrafficSettings.FORECAST_TIME_STEP, config.forecastTimeStep());
        result.set(JAVA_LONG, NativeAbi.TrafficSettings.MAXIMUM_FORECAST_STEPS, config.maximumForecastSteps());
        return result;
    }

    public static TrafficResult read(MemorySegment info) {
        return new TrafficResult(
                TrafficDecision.fromNative(info.get(JAVA_INT, NativeAbi.TrafficInfo.DECISION)),
                PathResultStatus.values()[info.get(JAVA_INT, NativeAbi.TrafficInfo.STATUS)],
                info.get(JAVA_DOUBLE, NativeAbi.TrafficInfo.CURRENT_SECONDS),
                info.get(JAVA_DOUBLE, NativeAbi.TrafficInfo.CANDIDATE_SECONDS),
                info.get(JAVA_LONG, NativeAbi.TrafficInfo.FORECAST_STEPS));
    }
}

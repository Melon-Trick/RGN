package fr.vriege.beyondthestar.internal.motion.avoidance;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.execution.NativeExecutionControl;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.motion.constraints.NativeTrajectoryConstraint;
import fr.vriege.beyondthestar.navigation.avoidance.AvoidanceAdmission;
import fr.vriege.beyondthestar.navigation.avoidance.AvoidanceIntentConfig;
import fr.vriege.beyondthestar.navigation.avoidance.AvoidanceIntentResult;
import fr.vriege.beyondthestar.navigation.avoidance.AvoidanceIntentStatus;
import fr.vriege.beyondthestar.navigation.avoidance.AvoidanceMotionIntent;
import fr.vriege.beyondthestar.navigation.avoidance.AvoidanceStepResult;
import fr.vriege.beyondthestar.navigation.avoidance.AvoidanceStepStatus;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;

/** Transport only: forecasting, cache validation and collective admission remain native. */
public final class NativeAvoidanceIntents {
    private NativeAvoidanceIntents() {}

    public static AvoidanceIntentResult step(
            NativeFunctions functions,
            NativeResource system,
            List<AvoidanceMotionIntent> sources,
            AvoidanceIntentConfig config) {
        return withInputs(functions, system, sources, config, List.of(), (handles, members, policy, out, arena) -> {
            functions.avoidance().avoidanceStepIntents(handles.getFirst(), members, sources.size(), policy, out);
            return readResult(out);
        });
    }

    @FunctionalInterface
    interface InputOperation<T> {
        T apply(
                List<MemorySegment> handles,
                MemorySegment members,
                MemorySegment policy,
                MemorySegment output,
                Arena arena);
    }

    static <T> T withInputs(
            NativeFunctions functions,
            NativeResource system,
            List<AvoidanceMotionIntent> sources,
            AvoidanceIntentConfig config,
            List<? extends NativeResource> extraOwners,
            InputOperation<T> operation) {
        if (sources.isEmpty() || sources.size() > config.maximumAgents())
            throw new IllegalArgumentException("invalid intent participant count");
        var input = List.copyOf(sources);
        var owners = new ArrayList<NativeResource>();
        owners.add(system);
        for (var source : input) if (source.controller() != null) owners.add(source.controller());
        owners.addAll(extraOwners);
        return NativeExecutionControl.withControl(
                functions,
                config.execution(),
                execution -> NativeResource.borrowAll(functions, owners, handles -> {
                    try (var arena = Arena.ofConfined()) {
                        var members = arena.allocate(
                                Math.multiplyExact((long) input.size(), NativeAbi.AvoidanceMotionIntent.SIZE), 8);
                        int handleIndex = 1;
                        for (int i = 0; i < input.size(); ++i) {
                            var source = input.get(i);
                            var target = members.asSlice(
                                    (long) i * NativeAbi.AvoidanceMotionIntent.SIZE,
                                    NativeAbi.AvoidanceMotionIntent.SIZE);
                            NativeStructures.initializeHeader(target, NativeAbi.AvoidanceMotionIntent.SIZE);
                            target.set(JAVA_LONG, NativeAbi.AvoidanceMotionIntent.AGENT, source.agent());
                            target.set(
                                    ADDRESS,
                                    NativeAbi.AvoidanceMotionIntent.CONTROLLER,
                                    source.controller() == null ? MemorySegment.NULL : handles.get(handleIndex++));
                            target.set(JAVA_LONG, NativeAbi.AvoidanceMotionIntent.REVISION, source.revision());
                        }
                        var policy = NativeStructures.structure(arena, NativeAbi.AvoidanceIntentSettings.SIZE);
                        policy.set(
                                JAVA_INT,
                                NativeAbi.AvoidanceIntentSettings.FORECAST_ALGORITHM,
                                config.forecastAlgorithm().nativeValue());
                        policy.set(JAVA_LONG, NativeAbi.AvoidanceIntentSettings.MAXIMUM_AGENTS, config.maximumAgents());
                        policy.set(
                                JAVA_LONG,
                                NativeAbi.AvoidanceIntentSettings.MAXIMUM_FORECAST_STEPS,
                                config.maximumForecastSteps());
                        policy.set(
                                JAVA_LONG,
                                NativeAbi.AvoidanceIntentSettings.MAXIMUM_PAIR_CHECKS,
                                config.maximumPairChecks());
                        policy.set(JAVA_LONG, NativeAbi.AvoidanceIntentSettings.MAXIMUM_BYTES, config.maximumBytes());
                        policy.set(JAVA_LONG, NativeAbi.AvoidanceIntentSettings.RETRY_STEPS, config.retrySteps());
                        policy.set(ADDRESS, NativeAbi.AvoidanceIntentSettings.EXECUTION, execution);
                        var out = NativeStructures.structure(arena, NativeAbi.AvoidanceIntentInfo.SIZE);
                        return NativeTrajectoryConstraint.checked(
                                () -> operation.apply(handles, members, policy, out, arena));
                    }
                }));
    }

    static AvoidanceIntentResult readResult(MemorySegment out) {
        return new AvoidanceIntentResult(
                AvoidanceAdmission.fromNative(out.get(JAVA_INT, NativeAbi.AvoidanceIntentInfo.ADMISSION)),
                AvoidanceIntentStatus.fromNative(out.get(JAVA_INT, NativeAbi.AvoidanceIntentInfo.STATUS)),
                PathResultStatus.values()[out.get(JAVA_INT, NativeAbi.AvoidanceIntentInfo.FORECAST_STATUS)],
                new AvoidanceStepResult(
                        AvoidanceStepStatus.fromNative(
                                out.get(JAVA_INT, NativeAbi.AvoidanceIntentInfo.REACTIVE_STATUS)),
                        out.get(JAVA_LONG, NativeAbi.AvoidanceIntentInfo.REACTIVE_AGENT),
                        out.get(JAVA_LONG, NativeAbi.AvoidanceIntentInfo.REACTIVE_ITERATIONS)),
                out.get(JAVA_LONG, NativeAbi.AvoidanceIntentInfo.AGENT),
                out.get(JAVA_LONG, NativeAbi.AvoidanceIntentInfo.OTHER_AGENT),
                out.get(JAVA_LONG, NativeAbi.AvoidanceIntentInfo.FORECAST_STEPS),
                out.get(JAVA_LONG, NativeAbi.AvoidanceIntentInfo.PAIR_CHECKS),
                out.get(JAVA_LONG, NativeAbi.AvoidanceIntentInfo.RETAINED_BYTES),
                out.get(JAVA_DOUBLE, NativeAbi.AvoidanceIntentInfo.CONFLICT_SECONDS),
                out.get(JAVA_INT, NativeAbi.AvoidanceIntentInfo.REUSED_REFUSAL) != 0);
    }
}

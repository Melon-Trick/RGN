package fr.vriege.beyondthestar.internal.motion.avoidance;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_INT;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.motion.constraints.NativeTrajectoryConstraint;
import fr.vriege.beyondthestar.navigation.avoidance.AvoidanceIntentCapture;
import fr.vriege.beyondthestar.navigation.avoidance.AvoidanceIntentCaptureStart;
import fr.vriege.beyondthestar.navigation.avoidance.AvoidanceIntentConfig;
import fr.vriege.beyondthestar.navigation.avoidance.AvoidanceIntentExecutionThread;
import fr.vriege.beyondthestar.navigation.avoidance.AvoidanceIntentResult;
import fr.vriege.beyondthestar.navigation.avoidance.AvoidanceMotionIntent;
import fr.vriege.beyondthestar.navigation.avoidance.AvoidanceSystem;
import fr.vriege.beyondthestar.navigation.avoidance.PreparedAvoidanceIntents;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Objects;
import java.util.Optional;

/** Preparation ownership and ABI transport. Native code owns every forecast and certificate. */
public final class NativePreparedAvoidanceIntents {
    private NativePreparedAvoidanceIntents() {}

    public static AvoidanceIntentCapture capture(
            NativeFunctions functions,
            AvoidanceSystem system,
            List<AvoidanceMotionIntent> intents,
            AvoidanceIntentConfig config,
            AvoidanceIntentCaptureStart start,
            AvoidanceIntentExecutionThread thread) {
        Objects.requireNonNull(start);
        Objects.requireNonNull(thread);
        return captureOwned(
                functions,
                system,
                intents,
                config,
                (solver, members, policy, output, info) -> functions
                        .avoidance()
                        .avoidanceCaptureIntents(
                                solver,
                                members,
                                intents.size(),
                                policy,
                                start.ordinal(),
                                thread.ordinal(),
                                output,
                                info));
    }

    public static AvoidanceIntentCapture begin(
            NativeFunctions functions,
            AvoidanceSystem system,
            List<AvoidanceMotionIntent> intents,
            AvoidanceIntentConfig config,
            AvoidanceIntentExecutionThread thread) {
        Objects.requireNonNull(thread);
        return captureOwned(
                functions,
                system,
                intents,
                config,
                (solver, members, policy, output, info) -> functions
                        .avoidance()
                        .avoidanceBeginIntentStep(
                                solver, members, intents.size(), policy, thread.ordinal(), output, info));
    }

    @FunctionalInterface
    private interface CaptureCall {
        void apply(
                MemorySegment solver,
                MemorySegment members,
                MemorySegment policy,
                MemorySegment output,
                MemorySegment info);
    }

    private static AvoidanceIntentCapture captureOwned(
            NativeFunctions functions,
            AvoidanceSystem system,
            List<AvoidanceMotionIntent> intents,
            AvoidanceIntentConfig config,
            CaptureCall capture) {
        if (Thread.currentThread().isVirtual())
            throw new IllegalStateException("capture requires a platform thread for native owner affinity");
        return NativeAvoidanceIntents.withInputs(
                functions, system, intents, config, List.of(), (handles, members, policy, info, arena) -> {
                    var output = arena.allocate(ADDRESS);
                    capture.apply(handles.getFirst(), members, policy, output, info);
                    var handle = output.get(ADDRESS, 0);
                    try {
                        var result = NativeAvoidanceIntents.readResult(info);
                        return new AvoidanceIntentCapture(
                                handle.address() == 0 ? null : new PreparedAvoidanceIntents(functions, handle), result);
                    } catch (RuntimeException | Error failure) {
                        if (handle.address() != 0) functions.avoidance().preparedAvoidanceIntentsDestroy(handle);
                        throw failure;
                    }
                });
    }

    public static Optional<AvoidanceIntentResult> diagnostic(NativeFunctions functions, MemorySegment work) {
        try (var arena = Arena.ofConfined()) {
            var ready = arena.allocate(JAVA_INT);
            var info = NativeStructures.structure(arena, NativeAbi.AvoidanceIntentInfo.SIZE);
            functions.avoidance().preparedAvoidanceIntentsInfo(work, ready, info);
            return ready.get(JAVA_INT, 0) == 0
                    ? Optional.empty()
                    : Optional.of(NativeAvoidanceIntents.readResult(info));
        }
    }

    public static boolean retain(NativeFunctions functions, AvoidanceSystem system, PreparedAvoidanceIntents work) {
        return NativeResource.borrowAll(functions, List.of(system, work), handles -> {
            try (var arena = Arena.ofConfined()) {
                var output = arena.allocate(JAVA_INT);
                return NativeTrajectoryConstraint.checked(() -> {
                    functions.avoidance().avoidanceRetainPreparedIntents(handles.getFirst(), handles.getLast(), output);
                    return output.get(JAVA_INT, 0) != 0;
                });
            }
        });
    }

    public static AvoidanceIntentResult admit(
            NativeFunctions functions,
            AvoidanceSystem system,
            PreparedAvoidanceIntents work,
            List<AvoidanceMotionIntent> intents,
            AvoidanceIntentConfig config,
            long elapsedSteps) {
        if (elapsedSteps < 0) throw new IllegalArgumentException("negative forecast index");
        return NativeAvoidanceIntents.withInputs(
                functions, system, intents, config, List.of(work), (handles, members, policy, info, arena) -> {
                    functions
                            .avoidance()
                            .avoidanceAdmitPreparedIntents(
                                    handles.getFirst(),
                                    handles.getLast(),
                                    members,
                                    intents.size(),
                                    policy,
                                    elapsedSteps,
                                    info);
                    return NativeAvoidanceIntents.readResult(info);
                });
    }

    public static AvoidanceIntentResult finish(
            NativeFunctions functions,
            AvoidanceSystem system,
            PreparedAvoidanceIntents work,
            List<AvoidanceMotionIntent> intents,
            AvoidanceIntentConfig config) {
        return NativeAvoidanceIntents.withInputs(
                functions, system, intents, config, List.of(work), (handles, members, policy, info, arena) -> {
                    functions
                            .avoidance()
                            .avoidanceFinishIntentStep(
                                    handles.getFirst(), handles.getLast(), members, intents.size(), policy, info);
                    return NativeAvoidanceIntents.readResult(info);
                });
    }
}

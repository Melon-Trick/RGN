package fr.vriege.beyondthestar.internal;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;

import fr.vriege.beyondthestar.navigation.coordination.MotionSchedule;
import fr.vriege.beyondthestar.navigation.coordination.MotionScheduleConfig;
import fr.vriege.beyondthestar.navigation.coordination.ReservationRecovery;
import fr.vriege.beyondthestar.navigation.coordination.ReservationRecoveryConfig;
import fr.vriege.beyondthestar.navigation.engine.actions.ActionPredictionContext;
import fr.vriege.beyondthestar.navigation.engine.actions.ActionPredictor;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandles;
import java.util.ArrayList;
import java.util.List;

/** Synchronous borrowed callback bridge; the route scheduler remains entirely native. */
public final class NativePlaybackSchedule {
    private NativePlaybackSchedule() {}

    private record Callback(NativeFunctions functions, ActionPredictor predictor) {}

    private static final MemorySegment PREDICT = NativeCallbackOwner.stub(
            MethodHandles.lookup(),
            "predict",
            int.class,
            FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS, ADDRESS),
            MemorySegment.class,
            MemorySegment.class,
            MemorySegment.class,
            float.class,
            MemorySegment.class,
            MemorySegment.class);

    public static MotionSchedule preview(
            NativeFunctions functions,
            MemorySegment playback,
            MovementState initial,
            MotionScheduleConfig config,
            ActionPredictor predictor) {
        try (var owner = new NativeCallbackOwner(predictor == null ? null : new Callback(functions, predictor))) {
            return NativeCallbackOwner.invokeChecked(() -> NativeMotionSchedules.preview(
                    config, (arena, settings, points, capacity, count, terminal, steps, status) -> {
                        var observed = NativeMemory.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
                        NativeMemory.writeMovementState(observed, initial);
                        functions.playbackSchedule(
                                playback,
                                observed,
                                settings,
                                predictor == null ? MemorySegment.NULL : PREDICT,
                                owner.token(),
                                points,
                                capacity,
                                count,
                                terminal,
                                steps,
                                status);
                    }));
        }
    }

    public static ReservationRecovery recover(
            NativeFunctions functions,
            MemorySegment engine,
            MemorySegment table,
            MemorySegment observations,
            List<ActionPredictor> predictors,
            ReservationRecoveryConfig config,
            boolean replan,
            MemorySegment goals) {
        return withPredictors(functions, predictors, (arena, callbacks, contexts) -> {
            var buffers = NativeReservationRecovery.allocate(arena, predictors.size(), config);
            var output = NativeReservationRecovery.descriptor(arena, buffers, predictors.size());
            if (replan)
                functions.engineReplanPlayback(
                        engine,
                        table,
                        observations,
                        predictors.size(),
                        callbacks,
                        contexts,
                        goals,
                        buffers.settings(),
                        output);
            else
                functions.engineRecoverPlayback(
                        engine,
                        table,
                        observations,
                        predictors.size(),
                        callbacks,
                        contexts,
                        buffers.settings(),
                        output);
            return NativeReservationRecovery.read(buffers, predictors.size());
        });
    }

    @FunctionalInterface
    interface PredictionCall<T> {
        T invoke(Arena arena, MemorySegment callbacks, MemorySegment contexts);
    }

    static <T> T withPredictors(NativeFunctions functions, List<ActionPredictor> predictors, PredictionCall<T> call) {
        var owners = new ArrayList<NativeCallbackOwner>();
        try (var arena = Arena.ofConfined()) {
            var callbacks = arena.allocate(ADDRESS, predictors.size());
            var contexts = arena.allocate(ADDRESS, predictors.size());
            for (int i = 0; i < predictors.size(); ++i) {
                var predictor = predictors.get(i);
                var owner = new NativeCallbackOwner(predictor == null ? null : new Callback(functions, predictor));
                owners.add(owner);
                callbacks.setAtIndex(ADDRESS, i, predictor == null ? MemorySegment.NULL : PREDICT);
                contexts.setAtIndex(ADDRESS, i, owner.token());
            }
            return NativeCallbackOwner.invokeChecked(() -> {
                try {
                    return call.invoke(arena, callbacks, contexts);
                } finally {
                    // Native formation workers have independent Java thread-local scopes.
                    // Inspect the shared owner after workers join, including native refusals.
                    for (var owner : owners) owner.rethrowFailure("action prediction failed");
                }
            });
        } finally {
            for (var owner : owners) owner.close();
        }
    }

    @SuppressWarnings("restricted")
    private static int predict(
            MemorySegment token,
            MemorySegment action,
            MemorySegment observed,
            float dt,
            MemorySegment proposed,
            MemorySegment complete) {
        try (var arena = Arena.ofConfined()) {
            var callback = NativeCallbackOwner.callback(token, Callback.class);
            var context = NativeActionCodec.readBorrowedCapture(
                            callback.functions(), action, arena, ActionPredictionContext::new)
                    .orElseThrow();
            var prediction = callback.predictor()
                    .predict(
                            context,
                            NativeMotionSchedules.readState(observed.reinterpret(NativeAbi.Size.MOVEMENT_STATE)),
                            dt);
            if (prediction == null) return 1;
            NativeMemory.writeMovementState(proposed.reinterpret(NativeAbi.Size.MOVEMENT_STATE), prediction.state());
            complete.reinterpret(Integer.BYTES).set(JAVA_INT, 0, prediction.complete() ? 1 : 0);
            return 0;
        } catch (Throwable error) {
            return NativeCallbackOwner.failed(token, error);
        }
    }
}

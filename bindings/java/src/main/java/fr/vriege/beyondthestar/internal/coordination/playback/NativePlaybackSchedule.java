package fr.vriege.beyondthestar.internal.coordination.playback;

import static java.lang.foreign.ValueLayout.ADDRESS;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.coordination.reservation.NativeReservationCbs;
import fr.vriege.beyondthestar.internal.coordination.reservation.NativeReservationRecovery;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import fr.vriege.beyondthestar.internal.motion.action.NativeActionPrediction;
import fr.vriege.beyondthestar.internal.motion.control.NativeControllerCodec;
import fr.vriege.beyondthestar.internal.motion.schedule.NativeMotionSchedules;
import fr.vriege.beyondthestar.navigation.coordination.MotionSchedule;
import fr.vriege.beyondthestar.navigation.coordination.MotionScheduleConfig;
import fr.vriege.beyondthestar.navigation.coordination.ReservationRecovery;
import fr.vriege.beyondthestar.navigation.coordination.ReservationRecoveryConfig;
import fr.vriege.beyondthestar.navigation.engine.actions.ActionPredictionContext;
import fr.vriege.beyondthestar.navigation.engine.actions.ActionPredictor;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;

/** Synchronous borrowed callback bridge; the route scheduler remains entirely native. */
public final class NativePlaybackSchedule {
    private NativePlaybackSchedule() {}

    private record Callback(NativeFunctions functions, ActionPredictor predictor)
            implements NativeActionPrediction.Callback {
        @Override
        @SuppressWarnings("restricted")
        public int predict(ActionPredictionContext context, MemorySegment observed, float dt, MemorySegment proposed) {
            var result = predictor.predict(
                    context, NativeMotionSchedules.readState(observed.reinterpret(NativeAbi.Size.MOVEMENT_STATE)), dt);
            if (result == null) return -1;
            NativeControllerCodec.writeMovementState(
                    proposed.reinterpret(NativeAbi.Size.MOVEMENT_STATE), result.state());
            return result.complete() ? 1 : 0;
        }
    }

    public static MotionSchedule preview(
            NativeFunctions functions,
            MemorySegment playback,
            MovementState initial,
            MotionScheduleConfig config,
            ActionPredictor predictor) {
        try (var owner = new NativeCallbackOwner(predictor == null ? null : new Callback(functions, predictor))) {
            return NativeCallbackOwner.invokeChecked(() -> NativeMotionSchedules.preview(
                    config, (arena, settings, points, capacity, count, terminal, steps, status) -> {
                        var observed = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
                        NativeControllerCodec.writeMovementState(observed, initial);
                        functions
                                .playback()
                                .playbackSchedule(
                                        playback,
                                        observed,
                                        settings,
                                        predictor == null ? MemorySegment.NULL : NativeActionPrediction.STUB,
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
            return NativeReservationCbs.borrow(
                    functions,
                    config,
                    () -> {
                        if (replan)
                            functions
                                    .enginePlayback()
                                    .engineReplanPlayback(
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
                            functions
                                    .enginePlayback()
                                    .engineRecoverPlayback(
                                            engine,
                                            table,
                                            observations,
                                            predictors.size(),
                                            callbacks,
                                            contexts,
                                            buffers.settings(),
                                            output);
                        return NativeReservationRecovery.read(buffers, predictors.size());
                    },
                    buffers);
        });
    }

    @FunctionalInterface
    public interface PredictionCall<T> {
        T invoke(Arena arena, MemorySegment callbacks, MemorySegment contexts);
    }

    public static <T> T withPredictors(
            NativeFunctions functions, List<ActionPredictor> predictors, PredictionCall<T> call) {
        var owners = new ArrayList<NativeCallbackOwner>();
        try (var arena = Arena.ofConfined()) {
            var callbacks = arena.allocate(ADDRESS, predictors.size());
            var contexts = arena.allocate(ADDRESS, predictors.size());
            for (int i = 0; i < predictors.size(); ++i) {
                var predictor = predictors.get(i);
                var owner = new NativeCallbackOwner(predictor == null ? null : new Callback(functions, predictor));
                owners.add(owner);
                callbacks.setAtIndex(ADDRESS, i, predictor == null ? MemorySegment.NULL : NativeActionPrediction.STUB);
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
}

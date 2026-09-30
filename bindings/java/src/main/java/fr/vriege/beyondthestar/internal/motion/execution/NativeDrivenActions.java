package fr.vriege.beyondthestar.internal.motion.execution;

import static java.lang.foreign.ValueLayout.ADDRESS;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import fr.vriege.beyondthestar.internal.motion.action.NativeActionPrediction;
import fr.vriege.beyondthestar.navigation.engine.actions.ActionPredictionContext;
import fr.vriege.beyondthestar.navigation.models.DrivenActionPredictor;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;

/** Borrowed full-body callbacks, owned through native worker completion. */
public final class NativeDrivenActions implements AutoCloseable {
    private record Callback(NativeFunctions functions, DrivenActionPredictor predictor)
            implements NativeActionPrediction.Callback {
        @Override
        @SuppressWarnings("restricted")
        public int predict(ActionPredictionContext context, MemorySegment observed, float dt, MemorySegment proposed) {
            var result = predictor.predict(
                    context, NativeDrivenMotion.readState(observed.reinterpret(NativeAbi.DrivenState.SIZE)), dt);
            if (result == null) return -1;
            NativeDrivenMotion.writeState(proposed.reinterpret(NativeAbi.DrivenState.SIZE), result.state());
            return result.interrupted() ? 2 : result.complete() ? 1 : 0;
        }
    }

    private final NativeFunctions functions;
    private final ArrayList<NativeCallbackOwner> owners = new ArrayList<>();

    public NativeDrivenActions(NativeFunctions functions) {
        this.functions = functions;
    }

    void write(MemorySegment settings, DrivenActionPredictor predictor) {
        if (predictor == null) return;
        var owner = new NativeCallbackOwner(new Callback(functions, predictor));
        owners.add(owner);
        settings.set(ADDRESS, NativeAbi.DrivenSettings.ACTION_PREDICTION, NativeActionPrediction.STUB);
        settings.set(ADDRESS, NativeAbi.DrivenSettings.ACTION_CONTEXT, owner.token());
    }

    @Override
    public void close() {
        try {
            for (var owner : owners) owner.rethrowFailure("full-body action prediction failed");
        } finally {
            for (var owner : owners) owner.close();
        }
    }
}

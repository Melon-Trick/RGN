package fr.vriege.beyondthestar.internal.motion.action;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import fr.vriege.beyondthestar.navigation.engine.actions.ActionPredictionContext;
import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandles;

/** Shared upcall lifetime, context decoding and failure boundary for action state codecs. */
public final class NativeActionPrediction {
    private NativeActionPrediction() {}

    public interface Callback {
        NativeFunctions functions();

        /** Returns -1 for refusal, 0 for an ongoing action, 1 for completion, or 2 for a full-body interruption. */
        int predict(ActionPredictionContext context, MemorySegment observed, float dt, MemorySegment proposed);
    }

    public static final MemorySegment STUB = NativeCallbackOwner.stub(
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
            int status = callback.predict(context, observed, dt, proposed);
            if (status < 0) return 1;
            complete.reinterpret(Integer.BYTES).set(JAVA_INT, 0, status);
            return 0;
        } catch (Throwable error) {
            return NativeCallbackOwner.failed(token, error);
        }
    }
}

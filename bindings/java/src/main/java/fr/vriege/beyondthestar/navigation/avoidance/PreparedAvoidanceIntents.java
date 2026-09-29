package fr.vriege.beyondthestar.navigation.avoidance;

import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativePreparedAvoidanceIntents;
import fr.vriege.beyondthestar.internal.NativeTrajectoryConstraint;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Optional;

/** Isolated native forecast owned by its capture platform thread. The host schedules execute;
 * no pool or thread is created. Join or withdraw every queued execution before close.
 * Inputs survive their source handles. Execution borrows this handle until it returns;
 * owner close during execution and every first close from another thread are refused.
 * A blocking host callback can delay cancellation; there is no wall-time guarantee. */
@SuppressWarnings("exports")
public final class PreparedAvoidanceIntents extends NativeResource {
    /** Infrastructure owner.
     * @param functions loaded runtime
     * @param handle owned preparation
     * @hidden */
    public PreparedAvoidanceIntents(NativeFunctions functions, MemorySegment handle) {
        super(functions, handle, Thread.currentThread());
    }

    /** Runs the native forecast exactly once on the owner or an admitted worker.
     * Native refusal is retained in diagnostic(); this publishes no movement. */
    public void execute() {
        withBorrowedHandle(value -> NativeTrajectoryConstraint.checked(() -> {
            nativeFunctions().preparedAvoidanceIntentsExecute(value);
            return null;
        }));
    }

    /** Reports completion without joining the worker.
     * @return whether a final diagnostic is available */
    public boolean ready() {
        return diagnostic().isPresent();
    }

    /** Copies the final native result without joining the worker.
     * @return empty while pending, otherwise the final forecast diagnostic */
    public Optional<AvoidanceIntentResult> diagnostic() {
        return withBorrowedHandle(value -> NativePreparedAvoidanceIntents.diagnostic(nativeFunctions(), value));
    }

    /** Publishes a speculative candidate on the owner without changing motion.
     * Ordinary reactive priority remains intact. Successful retention ends the job's
     * preparation control; later job cancellation does not revoke the candidate.
     * Every consuming step still checks its current execution control and observations.
     * @param system current native solver
     * @return whether the matching candidate was retained */
    public boolean retainIn(AvoidanceSystem system) {
        return NativePreparedAvoidanceIntents.retain(nativeFunctions(), system, this);
    }

    /** Certifies and atomically publishes one physical group step on the owner.
     * Preparation and live controls apply through publication. Divergent inputs,
     * stale terrain or interruption publish no movement.
     * @param system current native solver
     * @param intents complete current participant intentions
     * @param config current execution bounds
     * @param elapsedSteps exact common forecast index
     * @return physical admission or explicit refusal */
    public AvoidanceIntentResult admitIn(
            AvoidanceSystem system,
            List<AvoidanceMotionIntent> intents,
            AvoidanceIntentConfig config,
            long elapsedSteps) {
        return NativePreparedAvoidanceIntents.admit(nativeFunctions(), system, this, intents, config, elapsedSteps);
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().preparedAvoidanceIntentsDestroy(current);
    }
}

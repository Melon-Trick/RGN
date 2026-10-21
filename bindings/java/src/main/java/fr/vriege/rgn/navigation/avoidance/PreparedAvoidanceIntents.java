package fr.vriege.rgn.navigation.avoidance;

import fr.vriege.rgn.internal.calls.NativeFunctions;
import fr.vriege.rgn.internal.motion.avoidance.NativePreparedAvoidanceIntents;
import fr.vriege.rgn.internal.motion.constraints.NativeTrajectoryConstraint;
import fr.vriege.rgn.runtime.NativeResource;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Optional;
import java.util.function.Consumer;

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
            nativeFunctions().avoidance().preparedAvoidanceIntentsExecute(value);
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
     * At index zero the source preference matches the captured input (the derived
     * initial controller command for CONTROLLER_OBSERVATION); certified output
     * may correct it. Later suffixes retain exact next-command alignment.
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

    /** Finishes a required step once on its owner after ready(). Native code rechecks
     * every source and the solver transaction before publishing. Failed optional
     * forecasts may use the original certified reactive candidate; stale/cancelled
     * transactions never publish. Speculative captures cannot be finished as steps.
     * @param system original solver
     * @param intents unchanged source intentions
     * @param config current execution bounds
     * @return applied step or explicit refusal */
    public AvoidanceIntentResult finishStepIn(
            AvoidanceSystem system, List<AvoidanceMotionIntent> intents, AvoidanceIntentConfig config) {
        return NativePreparedAvoidanceIntents.finish(nativeFunctions(), system, this, intents, config);
    }

    /** Finishes with fluent execution bounds.
     * @param system original solver
     * @param intents unchanged source intentions
     * @param configure shared bounds and controls
     * @return applied step or explicit refusal */
    public AvoidanceIntentResult finishStepIn(
            AvoidanceSystem system, List<AvoidanceMotionIntent> intents, Consumer<AvoidanceIntentSetup> configure) {
        return finishStepIn(system, intents, AvoidanceIntentConfig.configured(configure));
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().avoidance().preparedAvoidanceIntentsDestroy(current);
    }
}

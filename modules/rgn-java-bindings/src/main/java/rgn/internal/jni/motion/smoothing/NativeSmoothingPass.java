// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.smoothing;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.function.Supplier;
import rgn.internal.jni.support.NativeCallback;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.motion.smoothing.SmoothingPass;
import rgn.support.Status;

/** Callback-local pass. The common query token owns its validity, never a retained address. */
public final class NativeSmoothingPass extends NativeCallback implements SmoothingPass {
    private final NativeQueryContext context;
    private boolean reportScopeStatus;
    private boolean operationActive;
    private NativeSmoothingPass(long token) { context = NativeQueryContext.open(token); }
    /** The direct pass reports failure without blocking the plan's final world revision check. */
    static final class StandaloneStrategy implements Strategy {
        private final Strategy strategy;
        private Throwable failure;
        StandaloneStrategy(Strategy strategy) { this.strategy = Objects.requireNonNull(strategy); }
        @Override
        public Result run(SmoothingPass pass, long work) {
            ((NativeSmoothingPass)pass).reportScopeStatus = true;
            try {
                return Objects.requireNonNull(strategy.run(pass, work));
            } catch (Throwable error) {
                failure = error;
                return new Result(Status.CALLBACK_FAILURE, 0);
            }
        }
        public void rethrowFailure() {
            if (failure != null)
                throw new IllegalStateException("RGN smoothing callback failed", failure);
        }
    }
    private static Object run(Strategy callback, long token, boolean publicPass) {
        var pass = new NativeSmoothingPass(token);
        pass.reportScopeStatus = publicPass;
        try (pass.context) {
            long available = pass.context.remainingWork();
            if (!publicPass)
                return Objects.requireNonNull(callback.run(pass, available));
            try {
                return Objects.requireNonNull(callback.run(pass, available));
            } catch (Throwable failure) {
                // Native code keeps the cause while it checks the live world.
                return failure;
            }
        }
    }
    private Status scopeStatus() {
        if (!reportScopeStatus)
            return Status.READY;
        if (!context.availableOnOwnerThread())
            return Status.STALE;
        return operationActive ? Status.REENTRANT : Status.READY;
    }
    private <T> T operate(Supplier<T> action) {
        operationActive = true;
        try {
            return action.get();
        } finally {
            operationActive = false;
        }
    }
    @Override
    public Info inspect() {
        var status = scopeStatus();
        return status == Status.READY ? inspectValue(context.token())
                                      : new Info(status, 0, 0, 0, 0, 0, 0, false);
    }
    @Override
    public ConfigurationResult configuration(InspectionLimits limits) {
        Objects.requireNonNull(limits);
        var status = scopeStatus();
        return status == Status.READY ? configurationValue(context.token(), limits)
                                      : new ConfigurationResult(status, Optional.empty(), 0, 0);
    }
    @Override
    public PhaseResult phase(long index) {
        var status = scopeStatus();
        if (status != Status.READY)
            return new PhaseResult(status, Optional.empty());
        if (index < 0)
            throw new IllegalArgumentException("Negative phase index");
        return phaseValue(context.token(), index);
    }
    @Override
    public Status keep() {
        var status = scopeStatus();
        return status == Status.READY ? operate(() -> keepValue(context.token())) : status;
    }
    @Override
    public Trial shortcut(long end) {
        var status = scopeStatus();
        if (status != Status.READY)
            return new Trial(status, false);
        if (end < 0)
            throw new IllegalArgumentException("Negative exclusive end");
        return operate(() -> shortcutValue(context.token(), end));
    }
    @Override
    public Trial reshape(List<Knot> knots) {
        return reshapeTrial(knots, null);
    }
    @Override
    public Trial reshape(List<Knot> knots, CurveConstraints constraints) {
        return reshapeTrial(knots, Objects.requireNonNull(constraints));
    }
    private Trial reshapeTrial(List<Knot> knots, CurveConstraints constraints) {
        var status = scopeStatus();
        return status == Status.READY
            ? operate(
                  () -> reshapeValue(context.token(), Objects.requireNonNull(knots), constraints))
            : new Trial(status, false);
    }
    private static native Info inspectValue(long token);
    private static native ConfigurationResult configurationValue(long token,
                                                                 InspectionLimits limits);
    private static native PhaseResult phaseValue(long token, long index);
    private static native Status keepValue(long token);
    private static native Trial shortcutValue(long token, long end);
    private static native Trial reshapeValue(long token, List<Knot> knots,
                                             CurveConstraints constraints);
}

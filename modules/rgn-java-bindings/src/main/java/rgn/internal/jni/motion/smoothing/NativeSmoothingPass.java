// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.smoothing;

import java.util.List;
import java.util.Objects;
import rgn.internal.jni.support.NativeCallback;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.motion.smoothing.SmoothingPass;
import rgn.support.Status;

/** Callback-local pass. The common query token owns its validity, never a retained address. */
public final class NativeSmoothingPass extends NativeCallback implements SmoothingPass {
    private final NativeQueryContext context;
    private NativeSmoothingPass(long token) { context = NativeQueryContext.open(token); }
    private static Result run(Strategy callback, long token) {
        var pass = new NativeSmoothingPass(token);
        try (pass.context) {
            return Objects.requireNonNull(callback.run(pass, pass.context.remainingWork()));
        }
    }
    @Override
    public Info inspect() {
        return inspectValue(context.token());
    }
    @Override
    public ConfigurationResult configuration(InspectionLimits limits) {
        return configurationValue(context.token(), Objects.requireNonNull(limits));
    }
    @Override
    public PhaseResult phase(long index) {
        if (index < 0)
            throw new IllegalArgumentException("Negative phase index");
        return phaseValue(context.token(), index);
    }
    @Override
    public Status keep() {
        return keepValue(context.token());
    }
    @Override
    public Trial shortcut(long end) {
        if (end < 0)
            throw new IllegalArgumentException("Negative exclusive end");
        return shortcutValue(context.token(), end);
    }
    @Override
    public Trial reshape(List<Knot> knots) {
        return reshapeValue(context.token(), Objects.requireNonNull(knots), null);
    }
    @Override
    public Trial reshape(List<Knot> knots, CurveConstraints constraints) {
        return reshapeValue(context.token(), Objects.requireNonNull(knots),
                            Objects.requireNonNull(constraints));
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

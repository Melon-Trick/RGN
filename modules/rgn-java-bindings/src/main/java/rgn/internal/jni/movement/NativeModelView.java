// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.movement;

import java.util.Objects;
import java.util.Optional;
import rgn.geometry.Vec3;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementModel;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.support.Revision;

/** Read-only selected model during coasting resolution. No candidate or owner is fabricated. */
public final class NativeModelView {
    public record Info(Revision revision, boolean passiveTranslation) {}
    public record Prediction(MovementStatus detail, MovementRefusal refusal,
                             Optional<HostMovementModel.Program> program) {}
    private final NativeQueryContext context;
    NativeModelView(NativeQueryContext context) { this.context = context; }
    public Info inspect() { return infoValue(context.token()); }
    public boolean supportsAdvance(double begin, double end) {
        return advanceValue(context.token(), begin, end);
    }
    /** Uses the selected model's actual prediction and existing callback credit/scratch. */
    public Prediction predict(MovementModel.Request request, Vec3 gravity) {
        return predictValue(context.token(), Objects.requireNonNull(request),
                            Objects.requireNonNull(gravity));
    }
    private static native Info infoValue(long token);
    private static native boolean advanceValue(long token, double begin, double end);
    private static native Prediction predictValue(long token, MovementModel.Request request,
                                                  Vec3 gravity);
}

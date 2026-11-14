// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.steering;
import java.util.Objects;
import rgn.internal.jni.support.NativeCallback;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringRecipe;
import rgn.support.Status;
/** Callback-local policy only; native bind selects and snapshots the composition. */
public final class NativeChoiceCallbacks extends NativeCallback {
    private NativeChoiceCallbacks() {}
    public static final class RecipeRefusal extends IllegalStateException {
        private RecipeRefusal() {}
    }
    private static final class Acquisition implements SteeringProgram.Acquisition {
        private final NativeQueryContext context;
        private final long branch;
        private SteeringRecipe.Axes axes;
        private Acquisition(NativeQueryContext context, long branch) {
            this.context = context;
            this.branch = branch;
        }
        public long branch() {
            context.token();
            return branch;
        }
        public SteeringRecipe.Axes recipe() {
            long token = context.token();
            if (axes == null) {
                axes = recipeValue(token);
                if (axes == null)
                    throw new RecipeRefusal();
            }
            return axes;
        }
        public long remainingWork() { return remainingValue(context.token()); }
        public boolean consume(long credits) { return consumeValue(context.token(), credits); }
    }
    /** Same scoped native recipe role for a following observation callback. */
    public static SteeringProgram.Acquisition acquisition(NativeQueryContext context, long branch) {
        Objects.requireNonNull(context).token();
        return new Acquisition(context, branch);
    }
    private static SteeringProgram.Observation acquire(SteeringProgram.ObservationSource source,
                                                       long branch, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(source.acquire(new Acquisition(context, branch)));
        } catch (RecipeRefusal refused) {
            return SteeringProgram.Observation.refused(Status.MEMORY_LIMIT, Steering.Issue.OTHER);
        }
    }
    private static native SteeringRecipe.Axes recipeValue(long token);
    private static native long remainingValue(long token);
    private static native boolean consumeValue(long token, long credits);
}

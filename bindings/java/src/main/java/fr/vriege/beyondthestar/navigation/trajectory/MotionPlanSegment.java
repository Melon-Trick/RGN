package fr.vriege.beyondthestar.navigation.trajectory;

import java.util.Objects;

/**
 * Independently owned provider-local plan and its range within its parent route.
 * Closing this capture does not close the parent plan; closing the parent does not invalidate it.
 * @param info immutable range and provider identity
 * @param plan native leaf, which this capture owns and closes
 */
public record MotionPlanSegment(MotionPlanSegmentInfo info, MotionPlan plan) implements AutoCloseable {
    /** Requires both range metadata and its independently owned plan. */
    public MotionPlanSegment {
        Objects.requireNonNull(info, "info");
        Objects.requireNonNull(plan, "plan");
    }

    /** Releases the provider-local capture; safe to call repeatedly. */
    @Override
    public void close() {
        plan.close();
    }
}

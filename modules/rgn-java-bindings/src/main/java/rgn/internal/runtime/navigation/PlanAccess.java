// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.navigation;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.OptionalLong;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.motion.following.PathFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.smoothing.SmoothingPass;
import rgn.motion.smoothing.SmoothingRegistry;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution;

/** Internal scoped cross-family access to the existing native owner. */
public final class PlanAccess {
    private PlanAccess() {}

    public static void checkOpen(NavigationPlan plan) { NativePlan.require(plan).requireOpen(); }
    public static Borrow borrow(NavigationPlan plan) {
        return new Borrow(NativePlan.require(plan), true);
    }
    public static Borrow read(NavigationPlan plan) {
        return new Borrow(NativePlan.require(plan), false);
    }

    public static MovementExecution sessionExecution(NavigationPlan plan) {
        var nativePlan = NativePlan.require(plan);
        nativePlan.requireOpen();
        return new NativeExecution(nativePlan, nativePlan.handle(), nativePlan.lifetime());
    }

    public static MovementExecution adoptExecution(NavigationPlan plan, MemorySegment admitted) {
        return NativePlan.require(plan).adoptExecution(admitted);
    }

    public static PlanSmoothing.Report smoothEpisode(NavigationPlan plan, PlanSmoothing.Input input,
                                                     OptionalLong episode,
                                                     SmoothingPass.Strategy strategy) {
        return NativePlan.require(plan).smooth(input, episode, strategy);
    }

    public static PlanSmoothing.Report smoothEpisodeWithRegistry(NavigationPlan plan,
                                                                 PlanSmoothing.Input input,
                                                                 OptionalLong episode,
                                                                 SmoothingRegistry registry) {
        return NativePlan.require(plan).smoothWithRegistry(input, episode, registry);
    }

    /**
     * O(1) temporary Java control object per cross-family scope, no retained map.
     * Native work, transfer buffers and the JDK arena costs are separate.
     * NativeExecution's frequent operations continue to access NativePlan directly.
     */
    public static final class Borrow implements AutoCloseable {
        private NativePlan plan;
        private final boolean exclusive;

        private Borrow(NativePlan plan, boolean exclusive) {
            if (exclusive)
                plan.enterNative();
            else
                plan.requireOpen();
            this.plan = plan;
            this.exclusive = exclusive;
        }

        private NativePlan active() {
            if (plan == null)
                throw new IllegalStateException("RGN plan borrow has ended");
            plan.requireOwner();
            if (!plan.lifetime().scope().isAlive())
                throw new IllegalStateException("RGN plan is closed");
            return plan;
        }

        public MemorySegment handle() { return active().handle(); }
        public Arena lifetime() { return active().lifetime(); }
        public HostCallbacks callbacks() { return active().callbacks(); }
        /** Call only after a native repair/reanchor reports a committed new episode. */
        public void adoptPreparationEpisode(NavigationPlan.Report report, Throwable failure) {
            if (!exclusive)
                throw new IllegalStateException(
                    "Preparation adoption requires exclusive plan access");
            active().adoptPreparationEpisode(report, failure);
        }
        public Throwable callbackFailure() { return active().callbackFailure(); }
        public PathFollowing.Admission follow(MovementExecution execution,
                                              PathFollowing.Request request) {
            return active().admitFollowing(execution, request);
        }

        /** Only after committed native admission without a following policy. */
        public void retireFollowing() { active().adoptFollowing(null, null); }

        @Override
        public void close() {
            if (plan == null)
                return;
            plan.requireOwner();
            if (exclusive)
                plan.leaveNative();
            plan = null;
        }
    }
}

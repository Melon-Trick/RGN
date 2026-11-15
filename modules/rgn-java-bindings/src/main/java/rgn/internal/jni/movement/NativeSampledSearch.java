// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.movement;
import java.util.Objects;
import rgn.internal.jni.navigation.context.RequestWorld;
import rgn.internal.jni.navigation.plan.BoundPlan;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.movement.MovementValidator;
import rgn.movement.MovementWorld;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.search.SampledSearchRequest;
import rgn.support.Status;

/** Bounded finite input; source, models, search and preparation are the C++ product. */
public final class NativeSampledSearch {
    private NativeSampledSearch() {}
    public static SampledSearchControls controls() { return controlsValue(); }
    public static NavigationPlan open(SampledSearchRequest input, MovementValidator validator) {
        Objects.requireNonNull(input);
        Objects.requireNonNull(validator);
        if (NativeRawQuery.ownerCallActive())
            throw new PlanningException(new NavigationPlan.Report(Status.REENTRANT, 0, 0, 0, 0),
                                        null);
        var world = RequestWorld.create(
            new AgentPlanRequest.World(input.world(), input.gravity(), validator));
        var result = openValue(input, world);
        if (result.plan().isEmpty())
            throw new PlanningException(new NavigationPlan.Report(result.report().status(),
                                                                  result.report().work(), 0, 0, 0),
                                        result.report().failure().orElse(null));
        var peer = result.plan().orElseThrow();
        boolean published = false;
        try {
            var plan = BoundPlan.adopt(peer);
            published = true;
            return plan;
        } finally {
            if (!published)
                peer.close();
        }
    }
    private static native SampledSearchControls controlsValue();
    private static native NativePlan.Build openValue(SampledSearchRequest input,
                                                     MovementWorld world);
}

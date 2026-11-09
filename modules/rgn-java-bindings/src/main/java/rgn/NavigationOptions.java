// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import rgn.internal.ffm.RgnNavigationOptions;
import rgn.internal.transport.following.FollowingWire;
import rgn.internal.transport.smoothing.SmoothingWire;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.following.PathFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan.Report;

/** Input sections borrowed during opening and resolved by the Ground or Volume owner. */
public record NavigationOptions(PlanSmoothing.Settings smoothing, PathFollowing.Settings following) {
    static MemorySegment write(Arena call, NavigationOptions options) {
        var output = RgnNavigationOptions.allocate(call);
        writeSmoothing(output, call, options);
        if (options.following() != null) {
            var settings = options.following();
            var wire = new SteeringWire(call, settings.limits().maximumWireBytes(),
                settings.limits().maximumKeyBytes());
            try {
                RgnNavigationOptions.following(output, FollowingWire.write(wire, settings, false));
            } catch (SteeringWire.Failure failure) {
                throw new PlanningException(new Report(failure.status, 0, 0, 0, 0), null);
            }
        }
        return output;
    }

    static void writeSmoothing(MemorySegment output, Arena call, NavigationOptions options) {
        if (options.smoothing() != null) {
            RgnNavigationOptions.smoothing(output, SmoothingWire.write(call, options.smoothing()));
        }
    }
}

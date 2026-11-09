// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.navigation;

import java.lang.foreign.SegmentAllocator;
import java.lang.foreign.MemorySegment;
import rgn.internal.ffm.RgnNavigationOptions;
import rgn.internal.transport.following.FollowingWire;
import rgn.internal.transport.smoothing.SmoothingWire;
import rgn.internal.transport.steering.SteeringWire;
import rgn.navigation.NavigationOptions;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan.Report;

public final class NavigationOptionsWire {
    private NavigationOptionsWire() {}

    public static MemorySegment write(SegmentAllocator call, NavigationOptions options) {
        var output = RgnNavigationOptions.allocate(call);
        writeSmoothing(output, call, options);
        if (options.following() != null) {
            var settings = options.following();
            var wire = new SteeringWire(
                call, settings.limits().maximumWireBytes(), settings.limits().maximumKeyBytes());
            try {
                RgnNavigationOptions.following(output, FollowingWire.write(wire, settings, false));
            } catch (SteeringWire.Failure failure) {
                throw new PlanningException(new Report(failure.status, 0, 0, 0, 0), null);
            }
        }
        return output;
    }

    public static void writeSmoothing(
        MemorySegment output, SegmentAllocator call, NavigationOptions options) {
        if (options.smoothing() != null) {
            RgnNavigationOptions.smoothing(output, SmoothingWire.write(call, options.smoothing()));
        }
    }
}

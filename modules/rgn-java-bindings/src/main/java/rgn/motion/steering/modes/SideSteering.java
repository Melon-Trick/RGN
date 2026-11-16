// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.steering.modes;

import java.util.Optional;
import rgn.geometry.Bounds;
import rgn.internal.jni.motion.steering.BoundSteeringGuide;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.Steering.Frame;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.Steering.PlaneCorrection;
import rgn.motion.steering.SteeringTargets.FixedLimits;
import rgn.movement.Observation;
import rgn.support.Revision;
import rgn.support.Status;

/** Lateral steering preferences relative to a host-observed guide. */
public final class SideSteering {
    public enum Side { LEFT, RIGHT }

    /** Allowed signed offsets along the frame's left axis, in world units. */
    public record Guide(Frame frame, double minimumOffset, double maximumOffset) {}

    public record GuideEpoch(Epoch steering, Revision guide) {}

    /** The sampled observation must match the current body. Both bounds are conservative in the guide frame. */
    public record PassingRequest(Observation current, Observation sampled, Bounds bodyEnvelope,
                                 Bounds obstacleEnvelope, Epoch epoch, double minimumOffset,
                                 double clearance) {}

    public record Outcome(Status status, Issue issue, Optional<PlaneCorrection> normal, long work,
                          long wireBytes) {}

    private SideSteering() {}

    public static Outcome keep(Guide guide, GuideEpoch expected, Side side, double offset,
                               FixedLimits limits) {
        return BoundSteeringGuide.keep(guide, expected, side, offset, limits.work(),
                                       limits.maximumWireBytes());
    }

    /** Size a lateral preference. The movement owner still validates the swept body. */
    public static Outcome pass(Guide guide, GuideEpoch expected, Side side, PassingRequest request,
                               FixedLimits limits) {
        return BoundSteeringGuide.pass(guide, expected, side, request, limits.work(),
                                       limits.maximumWireBytes());
    }
}

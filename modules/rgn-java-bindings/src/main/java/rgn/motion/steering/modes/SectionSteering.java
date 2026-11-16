// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.steering.modes;

import java.util.Optional;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.steering.BoundSteeringGuide;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.Steering.PlaneCorrection;
import rgn.motion.steering.Steering.Target;
import rgn.motion.steering.SteeringTargets.FixedLimits;
import rgn.motion.steering.SteeringTargets.Outcome;
import rgn.motion.steering.modes.SideSteering.Guide;
import rgn.motion.steering.modes.SideSteering.GuideEpoch;
import rgn.support.Revision;

/** Steering preferences from one host-defined section at an observed phase boundary. */
public final class SectionSteering {
    public record Lane(Guide guide, double length) {}

    /** The target is chosen by the host, for example inside an overlap with the next section. */
    public record Corridor(Bounds bounds, Vec3 target, Epoch epoch, Revision revision) {}

    public record Request(GuideEpoch expected, Vec3 position, double lookAhead) {}

    /** Compose the dated target with the returned linear strategy and optional normal. */
    public record
        Preference(Target target, String linearAlgorithm, Optional<PlaneCorrection> normal) {}

    private SectionSteering() {}

    public static Outcome<Preference> follow(Lane lane, Request request, FixedLimits limits) {
        return BoundSteeringGuide.followLane(lane, request, limits.work(),
                                             limits.maximumWireBytes());
    }

    public static Outcome<Preference> center(Lane lane, Request request, FixedLimits limits) {
        return BoundSteeringGuide.centerLane(lane, request, limits.work(),
                                             limits.maximumWireBytes());
    }

    /** The movement owner verifies the swept body and keeps the prior section protected during a handoff. */
    public static Outcome<Preference> follow(Corridor corridor, Request request,
                                             FixedLimits limits) {
        return BoundSteeringGuide.followCorridor(corridor, request, limits.work(),
                                                 limits.maximumWireBytes());
    }
}

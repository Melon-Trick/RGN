// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.steering;

import rgn.motion.steering.SteeringTargets.Outcome;
import rgn.motion.steering.modes.SectionSteering.Corridor;
import rgn.motion.steering.modes.SectionSteering.Lane;
import rgn.motion.steering.modes.SectionSteering.Preference;
import rgn.motion.steering.modes.SectionSteering.Request;
import rgn.motion.steering.modes.SideSteering;
import rgn.motion.steering.modes.SideSteering.Guide;
import rgn.motion.steering.modes.SideSteering.GuideEpoch;
import rgn.motion.steering.modes.SideSteering.PassingRequest;
import rgn.motion.steering.modes.SideSteering.Side;

/** JNI entry points for fixed lateral and section preferences. */
public final class BoundSteeringGuide {
    private BoundSteeringGuide() {}

    public static native SideSteering.Outcome keep(Guide guide, GuideEpoch expected, Side side,
                                                   double offset, long work, long wire);
    public static native SideSteering.Outcome pass(Guide guide, GuideEpoch expected, Side side,
                                                   PassingRequest request, long work, long wire);
    public static native Outcome<Preference> followLane(Lane lane, Request request, long work,
                                                        long wire);
    public static native Outcome<Preference> centerLane(Lane lane, Request request, long work,
                                                        long wire);
    public static native Outcome<Preference> followCorridor(Corridor corridor, Request request,
                                                            long work, long wire);
}

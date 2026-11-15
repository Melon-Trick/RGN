// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.steering;

import java.util.List;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.motion.steering.SteeringTargets.FixedLimits;
import rgn.motion.steering.modes.Flock;
import rgn.motion.steering.modes.QueueSteering;
import rgn.motion.steering.modes.TrafficSteering;
import rgn.motion.steering.modes.YieldSteering;

/** Synchronous preference queries on a borrowed native population. */
public final class NativePopulationGuidance {
    private NativePopulationGuidance() {}

    public static native Flock.Outcome flock(NativePopulation population, Flock.Request request,
                                             Flock.Limits limits);

    public static native Flock.BatchOutcome flockBatch(NativePopulation population,
                                                       Flock.Membership membership,
                                                       List<Flock.ActorRequest> requests,
                                                       Flock.BatchLimits limits);

    public static native QueueSteering.Outcome queue(NativePopulation population,
                                                     QueueSteering.Link link,
                                                     QueueSteering.Request request,
                                                     FixedLimits limits);

    public static native YieldSteering.Outcome yield(NativePopulation population,
                                                     YieldSteering.Directive directive,
                                                     YieldSteering.Request request,
                                                     FixedLimits limits);

    public static native TrafficSteering.Outcome overtake(NativePopulation population,
                                                          TrafficSteering.Request request,
                                                          TrafficSteering.Overtake maneuver,
                                                          FixedLimits limits);

    public static native TrafficSteering.Outcome merge(NativePopulation population,
                                                       TrafficSteering.Request request,
                                                       TrafficSteering.Merge maneuver,
                                                       FixedLimits limits);
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.steering;

import rgn.geometry.Vec3;
import rgn.motion.steering.Steering.Direction;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.Steering.Frame;
import rgn.motion.steering.Steering.Lead;
import rgn.motion.steering.Steering.PredictionSettings;
import rgn.motion.steering.Steering.Target;
import rgn.motion.steering.SteeringTargets.CollectionLimits;
import rgn.motion.steering.SteeringTargets.Destinations;
import rgn.motion.steering.SteeringTargets.Exploration;
import rgn.motion.steering.SteeringTargets.FixedLimits;
import rgn.motion.steering.SteeringTargets.Interception;
import rgn.motion.steering.SteeringTargets.LocalPose;
import rgn.motion.steering.SteeringTargets.Outcome;
import rgn.motion.steering.SteeringTargets.Pose;
import rgn.motion.steering.SteeringTargets.PredictedMotion;
import rgn.motion.steering.SteeringTargets.RandomPoint;
import rgn.motion.steering.SteeringTargets.Region;
import rgn.motion.steering.SteeringTargets.Sample;
import rgn.motion.steering.SteeringTargets.Trail;
import rgn.motion.steering.SteeringTargets.TrailSettings;
import rgn.motion.steering.SteeringTargets.WanderSettings;

/** JNI entry points for fixed target and pose proposals. */
public final class BoundSteeringTargets {
    private BoundSteeringTargets() {}

    public static native Outcome<PredictedMotion> predictLead(Target target, Epoch epoch, Lead lead,
                                                              PredictionSettings settings,
                                                              long work, long wire);
    public static native Outcome<Interception> intercept(Vec3 observer, Target target, Epoch epoch,
                                                         double maximumSpeed, double horizon,
                                                         long work, long wire);
    public static native Outcome<Target> offset(Frame frame, Vec3 localOffset, Epoch expected,
                                                long work, long wire);
    public static native Outcome<Pose> pose(Frame frame, LocalPose local, Epoch expected, long work,
                                            long wire);

    public static native Outcome<Target> trail(Trail trail, Epoch expected, TrailSettings settings,
                                               CollectionLimits limits);
    public static native Outcome<Target> region(Region region, Vec3 observedPosition,
                                                Epoch expected, CollectionLimits limits);
    public static native Exploration<Direction> wander(Vec3 heading, Vec3 planeNormal,
                                                       WanderSettings settings, Sample sample,
                                                       FixedLimits limits);
    public static native Exploration<RandomPoint>
    randomPoint(Destinations destinations, Epoch expected, Sample sample, CollectionLimits limits);
}

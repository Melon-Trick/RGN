// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.steering;

import rgn.geometry.Vec3;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.Steering.Frame;
import rgn.motion.steering.Steering.Lead;
import rgn.motion.steering.Steering.PredictionSettings;
import rgn.motion.steering.Steering.Target;
import rgn.motion.steering.SteeringTargets.Interception;
import rgn.motion.steering.SteeringTargets.LocalPose;
import rgn.motion.steering.SteeringTargets.Outcome;
import rgn.motion.steering.SteeringTargets.Pose;
import rgn.motion.steering.SteeringTargets.PredictedMotion;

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
}

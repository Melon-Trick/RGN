// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.steering;

import rgn.motion.steering.Steering.Drive;
import rgn.motion.steering.Steering.PlaneCorrection;
import rgn.motion.steering.SteeringTargets.Outcome;
import rgn.motion.steering.modes.FieldSteering.ClimbSupport;
import rgn.motion.steering.modes.FieldSteering.Observed;
import rgn.motion.steering.modes.FieldSteering.SurfaceReference;
import rgn.motion.steering.modes.FieldSteering.SurfaceSample;
import rgn.motion.steering.modes.FieldSteering.TerrainSettings;
import rgn.motion.steering.modes.FieldSteering.VectorSample;
import rgn.support.Revision;

/** JNI entry points for the autonomous field preferences. */
public final class BoundFieldSteering {
    private BoundFieldSteering() {}

    public static native Outcome<Drive> vector(VectorSample sample, Observed current, long work,
                                               long maximumWireBytes);
    public static native Outcome<Drive> surfaceFlow(VectorSample sample, SurfaceSample surface,
                                                    Observed current, long work,
                                                    long maximumWireBytes);
    public static native Outcome<PlaneCorrection> surface(SurfaceReference sample, Observed current,
                                                          double signedDistance, long work,
                                                          long maximumWireBytes);
    public static native Outcome<PlaneCorrection> terrain(SurfaceReference sample, Observed current,
                                                          TerrainSettings settings, long work,
                                                          long maximumWireBytes);
    public static native Outcome<Drive> climb(VectorSample sample, ClimbSupport support,
                                              Observed current, Revision movement, long work,
                                              long maximumWireBytes);
}

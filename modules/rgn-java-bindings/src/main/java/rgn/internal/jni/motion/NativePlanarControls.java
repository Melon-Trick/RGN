// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion;

import rgn.geometry.Vec3;
import rgn.motion.controls.PlanarControls.Frame;
import rgn.motion.controls.PlanarControls.Selection;
import rgn.motion.controls.PlanarControls.Settings;
import rgn.motion.controls.PlanarDrive;

public final class NativePlanarControls {
    private NativePlanarControls() {}
    public static native boolean valid(Settings settings);
    public static native Vec3 direction(Frame frame, int longitudinal, int lateral);
    public static native Selection select(Vec3 desired, Vec3 viewForward, Settings settings);
    public static native boolean validDrive(PlanarDrive.Settings settings);
    public static native PlanarDrive.Result drive(PlanarDrive.Settings settings,
                                                  PlanarDrive.Input input);
}

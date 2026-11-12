// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.geometry;

import rgn.geometry.Rotation;
import rgn.geometry.Vec3;

public final class NativeRotation {
    private NativeRotation() {}
    public static native Rotation.Inspection inspect(Rotation value);
    public static native Rotation.Applied apply(Rotation value, Vec3 vector, boolean inverse);
}

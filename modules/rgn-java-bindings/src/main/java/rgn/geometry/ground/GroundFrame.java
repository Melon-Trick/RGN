// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.geometry.ground;

import java.util.Optional;
import rgn.geometry.Vec3;
import rgn.internal.jni.geometry.NativeGeometry;
import rgn.navigation.ground.GroundRequest.Up;

/** The native six-axis Ground frame, including its fixed yaw. No physics certificate. */
public record GroundFrame(Vec3 origin, Up up) {
    public Optional<Vec3> toLocal(Vec3 world) { return NativeGeometry.apply(this, world, true); }
    public Optional<Vec3> toWorld(Vec3 local) { return NativeGeometry.apply(this, local, false); }
}

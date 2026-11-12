// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.geometry.ground;

import java.util.Optional;
import rgn.geometry.Vec3;
import rgn.internal.transport.geometry.GeometryOperations;
import rgn.navigation.ground.GroundRequest.Up;

/** The native six-axis Ground frame, including its fixed yaw. No physics certificate. */
public record GroundFrame(Vec3 origin, Up up) {
    public Optional<Vec3> toLocal(Vec3 world) {
        return GeometryOperations.apply(this, world, true);
    }
    public Optional<Vec3> toWorld(Vec3 local) {
        return GeometryOperations.apply(this, local, false);
    }
}

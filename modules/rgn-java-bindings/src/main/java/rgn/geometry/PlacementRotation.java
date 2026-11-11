// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.geometry;

import java.util.Objects;

/** Common rotation and per-component round-trip error bounds for mixed/regional placements. */
public record
    PlacementRotation(Rotation rotation, double maximumPositionError, double maximumVelocityError) {
    public PlacementRotation { Objects.requireNonNull(rotation); }
    public PlacementRotation(double scalar, Vec3 vector, double maximumPositionError,
                             double maximumVelocityError) {
        this(new Rotation.Quaternion(scalar, vector), maximumPositionError, maximumVelocityError);
    }
}

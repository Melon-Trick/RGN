// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.geometry;

import java.util.Optional;
import rgn.internal.transport.geometry.GeometryOperations;

/** Double coordinates in the frame and units of the owning query. Operations require a loaded RGN native library. */
public record Vec3(double x, double y, double z) {
    public boolean finite() { return GeometryOperations.finite(this); }
    public double length() { return GeometryOperations.length(this); }
    public Optional<Vec3> unit() { return GeometryOperations.unit(this); }
    /** Native scalar ==, including +0 == -0 and NaN != NaN; record equals is unchanged. */
    public boolean sameCoordinates(Vec3 other) {
        return GeometryOperations.sameCoordinates(this, other);
    }
    public Vec3 add(Vec3 other) { return GeometryOperations.add(this, other); }
    public Vec3 subtract(Vec3 other) { return GeometryOperations.subtract(this, other); }
    public Vec3 multiply(double scale) { return GeometryOperations.multiply(this, scale); }
    public Vec3 divide(double scale) { return GeometryOperations.divide(this, scale); }
    public double dot(Vec3 other) { return GeometryOperations.dot(this, other); }
    public Vec3 cross(Vec3 other) { return GeometryOperations.cross(this, other); }
}

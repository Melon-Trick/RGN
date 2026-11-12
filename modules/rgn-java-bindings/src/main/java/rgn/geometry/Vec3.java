// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.geometry;

import java.util.Optional;
import rgn.internal.jni.geometry.NativeGeometry;

/** Double coordinates in the frame and units of the owning query. Operations require a loaded RGN native library. */
public record Vec3(double x, double y, double z) {
    public boolean finite() { return NativeGeometry.finite(this); }
    public double length() { return NativeGeometry.length(this); }
    public Optional<Vec3> unit() { return NativeGeometry.unit(this); }
    /** Native scalar ==, including +0 == -0 and NaN != NaN; record equals is unchanged. */
    public boolean sameCoordinates(Vec3 other) {
        return NativeGeometry.sameCoordinates(this, other);
    }
    public Vec3 add(Vec3 other) { return NativeGeometry.add(this, other); }
    public Vec3 subtract(Vec3 other) { return NativeGeometry.subtract(this, other); }
    public Vec3 multiply(double scale) { return NativeGeometry.multiply(this, scale); }
    public Vec3 divide(double scale) { return NativeGeometry.divide(this, scale); }
    public double dot(Vec3 other) { return NativeGeometry.dot(this, other); }
    public Vec3 cross(Vec3 other) { return NativeGeometry.cross(this, other); }
}

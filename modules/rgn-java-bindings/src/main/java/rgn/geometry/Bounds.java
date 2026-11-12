// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.geometry;

import java.util.Optional;
import rgn.internal.jni.geometry.NativeGeometry;

/** Axis-aligned bounds supplied by the owning geometry contract. Operations require a loaded RGN native library. */
public record Bounds(Vec3 minimum, Vec3 maximum) {
    public enum PointRelation { INSIDE, OUTSIDE, INVALID }
    /** Finite, ordered corners required; degenerate envelopes are accepted. */
    public static Optional<Bounds> fromCorners(Vec3 minimum, Vec3 maximum) {
        return NativeGeometry.fromCorners(minimum, maximum);
    }
    public static Optional<Bounds> fromTriangle(Triangle triangle) {
        return NativeGeometry.fromTriangle(triangle);
    }
    public Vec3 center() { return NativeGeometry.center(this); }
    public PointRelation classify(Vec3 point) { return NativeGeometry.classify(this, point); }
    public boolean overlaps(Bounds other) { return NativeGeometry.overlaps(this, other); }
    public Bounds merged(Bounds other) { return NativeGeometry.merged(this, other); }
}

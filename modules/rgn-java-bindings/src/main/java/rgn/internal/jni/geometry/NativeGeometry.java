// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.geometry;

import java.util.Optional;
import rgn.geometry.Bounds;
import rgn.geometry.Triangle;
import rgn.geometry.Vec3;
import rgn.geometry.ground.GroundFrame;
import rgn.geometry.ground.GroundMesh.Settings;

/** Typed JNI values. All calculations and validation belong to the C++ kernel. */
public final class NativeGeometry {
    private NativeGeometry() {}
    public static native boolean finite(Vec3 value);
    public static native double length(Vec3 value);
    public static Optional<Vec3> unit(Vec3 value) { return Optional.ofNullable(unitValue(value)); }
    private static native Vec3 unitValue(Vec3 value);
    public static native boolean sameCoordinates(Vec3 first, Vec3 second);
    public static native Vec3 add(Vec3 first, Vec3 second);
    public static native Vec3 subtract(Vec3 first, Vec3 second);
    public static native Vec3 multiply(Vec3 value, double scalar);
    public static native Vec3 divide(Vec3 value, double scalar);
    public static native double dot(Vec3 first, Vec3 second);
    public static native Vec3 cross(Vec3 first, Vec3 second);
    public static Optional<Bounds> fromCorners(Vec3 minimum, Vec3 maximum) {
        return Optional.ofNullable(cornersValue(minimum, maximum));
    }
    private static native Bounds cornersValue(Vec3 minimum, Vec3 maximum);
    public static Optional<Bounds> fromTriangle(Triangle value) {
        return Optional.ofNullable(triangleValue(value));
    }
    private static native Bounds triangleValue(Triangle value);
    public static native Vec3 center(Bounds value);
    public static native Bounds.PointRelation classify(Bounds value, Vec3 point);
    public static native boolean overlaps(Bounds first, Bounds second);
    public static native Bounds merged(Bounds first, Bounds second);
    public static Optional<Vec3> apply(GroundFrame frame, Vec3 point, boolean inverse) {
        return Optional.ofNullable(frameValue(frame, point, inverse));
    }
    private static native Vec3 frameValue(GroundFrame frame, Vec3 point, boolean inverse);
    public static native boolean valid(Settings settings);
}

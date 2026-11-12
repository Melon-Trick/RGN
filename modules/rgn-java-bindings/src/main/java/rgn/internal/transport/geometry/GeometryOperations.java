// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.geometry;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.util.Optional;
import rgn.geometry.Bounds;
import rgn.geometry.GeometryException;
import rgn.geometry.Triangle;
import rgn.geometry.Vec3;
import rgn.geometry.ground.GroundFrame;
import rgn.geometry.ground.GroundMesh.Settings;
import rgn.internal.ffm.RgnBounds;
import rgn.internal.ffm.RgnBoundsResult;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnTriangle;
import rgn.internal.ffm.RgnVec3;
import rgn.internal.ffm.RgnVectorResult;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.ground.GroundWire;
import rgn.support.Status;

/** Synchronous fixed-size values only. All geometry calculations remain in C++. */
public final class GeometryOperations {
    private GeometryOperations() {}
    private record VectorValue(Optional<Vec3> vector, double scalar, int value) {}
    private record BoxValue(Optional<Bounds> bounds, Vec3 point, int value) {}
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static void ready(int code) {
        var status = NativeStatus.decode(code);
        if (status != Status.READY)
            throw new GeometryException(status);
    }
    private static boolean flag(int value) {
        if (value != 0 && value != 1)
            throw new LinkageError("Invalid geometry presence/predicate");
        return value != 0;
    }
    private static MemorySegment vector(Arena call, Vec3 value) {
        var out = RgnVec3.allocate(call);
        GeometryWire.write(out, value);
        return out;
    }
    private static VectorValue read(MemorySegment out) {
        return new VectorValue(flag(RgnVectorResult.hasValue(out))
                                   ? Optional.of(GeometryWire.point(RgnVectorResult.vector(out)))
                                   : Optional.empty(),
                               RgnVectorResult.scalar(out), RgnVectorResult.value(out));
    }
    private static VectorValue evaluate(int op, Vec3 a, Vec3 b, double scalar) {
        try (var call = Arena.ofConfined()) {
            var out = RgnVectorResult.allocate(call);
            ready(RgnNative.rgnVectorEvaluate(op, vector(call, a), vector(call, b), scalar, out));
            return read(out);
        }
    }
    public static boolean finite(Vec3 a) {
        return flag(evaluate(RgnNative.rgnVecFinite(), a, ZERO, 0).value());
    }
    public static double length(Vec3 a) {
        return evaluate(RgnNative.rgnVecLength(), a, ZERO, 0).scalar();
    }
    public static Optional<Vec3> unit(Vec3 a) {
        return evaluate(RgnNative.rgnVecUnit(), a, ZERO, 0).vector();
    }
    public static boolean sameCoordinates(Vec3 a, Vec3 b) {
        return flag(evaluate(RgnNative.rgnVecEqual(), a, b, 0).value());
    }
    public static Vec3 add(Vec3 a, Vec3 b) {
        return evaluate(RgnNative.rgnVecAdd(), a, b, 0).vector().orElseThrow();
    }
    public static Vec3 subtract(Vec3 a, Vec3 b) {
        return evaluate(RgnNative.rgnVecSubtract(), a, b, 0).vector().orElseThrow();
    }
    public static Vec3 multiply(Vec3 a, double scalar) {
        return evaluate(RgnNative.rgnVecMultiply(), a, ZERO, scalar).vector().orElseThrow();
    }
    public static Vec3 divide(Vec3 a, double scalar) {
        return evaluate(RgnNative.rgnVecDivide(), a, ZERO, scalar).vector().orElseThrow();
    }
    public static double dot(Vec3 a, Vec3 b) {
        return evaluate(RgnNative.rgnVecDot(), a, b, 0).scalar();
    }
    public static Vec3 cross(Vec3 a, Vec3 b) {
        return evaluate(RgnNative.rgnVecCross(), a, b, 0).vector().orElseThrow();
    }
    private static MemorySegment bounds(Arena call, Bounds value) {
        if (value == null)
            return MemorySegment.NULL;
        var out = RgnBounds.allocate(call);
        GeometryWire.write(out, value);
        return out;
    }
    private static BoxValue box(int op, Bounds first, Bounds second, Triangle triangle,
                                Vec3 point) {
        try (var call = Arena.ofConfined()) {
            var input = MemorySegment.NULL;
            if (triangle != null) {
                input = RgnTriangle.allocate(call);
                GeometryWire.write(input, triangle);
            }
            var out = RgnBoundsResult.allocate(call);
            ready(RgnNative.rgnBoundsEvaluate(op, bounds(call, first), bounds(call, second), input,
                                              vector(call, point), out));
            return new BoxValue(flag(RgnBoundsResult.hasValue(out))
                                    ? Optional.of(GeometryWire.bounds(RgnBoundsResult.bounds(out)))
                                    : Optional.empty(),
                                GeometryWire.point(RgnBoundsResult.point(out)),
                                RgnBoundsResult.value(out));
        }
    }
    public static Optional<Bounds> fromCorners(Vec3 minimum, Vec3 maximum) {
        return box(RgnNative.rgnBoxCorners(), new Bounds(minimum, maximum), null, null, ZERO)
            .bounds();
    }
    public static Optional<Bounds> fromTriangle(Triangle triangle) {
        return box(RgnNative.rgnBoxTriangle(), null, null, triangle, ZERO).bounds();
    }
    public static Vec3 center(Bounds a) {
        return box(RgnNative.rgnBoxCenter(), a, null, null, ZERO).point();
    }
    public static Bounds.PointRelation classify(Bounds a, Vec3 point) {
        int code = box(RgnNative.rgnBoxClassify(), a, null, null, point).value();
        if (code == RgnNative.rgnPointInside())
            return Bounds.PointRelation.INSIDE;
        if (code == RgnNative.rgnPointOutside())
            return Bounds.PointRelation.OUTSIDE;
        if (code == RgnNative.rgnPointInvalid())
            return Bounds.PointRelation.INVALID;
        throw new LinkageError("Invalid geometry point relation");
    }
    public static boolean overlaps(Bounds a, Bounds b) {
        return flag(box(RgnNative.rgnBoxOverlaps(), a, b, null, ZERO).value());
    }
    public static Bounds merged(Bounds a, Bounds b) {
        return box(RgnNative.rgnBoxMerged(), a, b, null, ZERO).bounds().orElseThrow();
    }
    public static Optional<Vec3> apply(GroundFrame frame, Vec3 point, boolean inverse) {
        try (var call = Arena.ofConfined()) {
            var out = RgnVectorResult.allocate(call);
            ready(RgnNative.rgnGroundFrameApply(vector(call, frame.origin()),
                                                GroundWire.up(frame.up()), vector(call, point),
                                                inverse ? 1 : 0, out));
            return read(out).vector();
        }
    }
    public static boolean valid(Settings settings) {
        try (var call = Arena.ofConfined()) {
            var out = call.allocate(ValueLayout.JAVA_INT);
            ready(RgnNative.rgnGroundSettingsValid(GroundMeshWire.settings(call, settings), out));
            return flag(out.get(ValueLayout.JAVA_INT, 0));
        }
    }
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.file.Path;
import rgn.geometry.Rotation;
import rgn.geometry.Rotation.Axis;
import rgn.geometry.Vec3;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnRotationInput;
import rgn.internal.ffm.RgnVec3;
import rgn.internal.transport.FfmLibrary;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.geometry.RotationWire;
import rgn.navigation.mixed.MixedPlanner;
import rgn.support.Status;

public final class RotationContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final Rotation.Cardinal IDENTITY =
        new Rotation.Cardinal(Axis.POSITIVE_X, Axis.POSITIVE_Y, Axis.POSITIVE_Z);
    private static void require(boolean value, String text) {
        if (!value)
            throw new AssertionError(text);
    }
    private static Vec3 unit(Axis axis) {
        return switch (axis) {
            case POSITIVE_X -> new Vec3(1, 0, 0);
            case NEGATIVE_X -> new Vec3(-1, 0, 0);
            case POSITIVE_Y -> new Vec3(0, 1, 0);
            case NEGATIVE_Y -> new Vec3(0, -1, 0);
            case POSITIVE_Z -> new Vec3(0, 0, 1);
            case NEGATIVE_Z -> new Vec3(0, 0, -1);
        };
    }
    // Independent determinant oracle in the test, never in the Java product.
    private static boolean direct(Axis x, Axis y, Axis z) {
        var a = unit(x);
        var b = unit(y);
        var c = unit(z);
        return a.x() * (b.y() * c.z() - b.z() * c.y()) - b.x() * (a.y() * c.z() - a.z() * c.y()) +
            c.x() * (a.y() * b.z() - a.z() * b.y()) ==
            1;
    }
    private static Vec3 ready(Rotation.Applied result) {
        require(result.status() == Status.READY, "transformation ready: " + result);
        return result.value().orElseThrow();
    }
    private static void numeric(Vec3 actual, Vec3 expected) {
        require(actual.x() == expected.x() && actual.y() == expected.y() &&
                    actual.z() == expected.z(),
                "component direction: " + actual + " != " + expected);
    }
    private static void exact(Vec3 actual, Vec3 expected) {
        require(
            Double.doubleToRawLongBits(actual.x()) == Double.doubleToRawLongBits(expected.x()) &&
                Double.doubleToRawLongBits(actual.y()) ==
                    Double.doubleToRawLongBits(expected.y()) &&
                Double.doubleToRawLongBits(actual.z()) == Double.doubleToRawLongBits(expected.z()),
            "exact finite bits: " + actual + " != " + expected);
    }
    private static void refused(Rotation.Applied result, Status status) {
        require(result.status() == status && result.value().isEmpty(),
                "no partial value: " + result);
    }
    private static void axes() {
        int accepted = 0, rejected = 0;
        for (var x : Axis.values())
            for (var y : Axis.values())
                for (var z : Axis.values()) {
                    var rotation = new Rotation.Cardinal(x, y, z);
                    var report = rotation.inspect();
                    if (direct(x, y, z)) {
                        ++accepted;
                        require(report.status() == Status.READY && report.cardinal(),
                                "direct axes accepted");
                        numeric(ready(rotation.rotate(new Vec3(1, 0, 0))), unit(x));
                        numeric(ready(rotation.rotate(new Vec3(0, 1, 0))), unit(y));
                        numeric(ready(rotation.rotate(new Vec3(0, 0, 1))), unit(z));
                    } else {
                        ++rejected;
                        require(report.status() == Status.INVALID && !report.cardinal(),
                                "reflection/repetition refused");
                        refused(rotation.rotate(new Vec3(1, 2, 3)), Status.INVALID);
                    }
                }
        require(accepted == 24 && rejected == 192, "all 216 triples, exactly 24 direct rotations");
    }
    private static void values() {
        var vectors = new Vec3[] {new Vec3(Double.MAX_VALUE, Double.MIN_VALUE, -0.0),
                                  new Vec3(-Double.MAX_VALUE, -Double.MIN_NORMAL, 1e300),
                                  new Vec3(.25, 3, -9)};
        for (var x : Axis.values())
            for (var y : Axis.values())
                for (var z : Axis.values()) {
                    if (!direct(x, y, z))
                        continue;
                    var rotation = new Rotation.Cardinal(x, y, z);
                    for (var vector : vectors)
                        exact(ready(rotation.unrotate(ready(rotation.rotate(vector)))), vector);
                }
        var quarter = new Rotation.Cardinal(Axis.NEGATIVE_Z, Axis.POSITIVE_Y, Axis.POSITIVE_X);
        exact(ready(quarter.rotate(vectors[0])),
              new Vec3(-0.0, Double.MIN_VALUE, -Double.MAX_VALUE));
        var general = new Rotation.Quaternion(2, new Vec3(0, 1, 0));
        require(general.inspect().status() == Status.READY && !general.inspect().cardinal(),
                "general representation");
        var transformed = ready(general.rotate(new Vec3(5, 7, 0)));
        require(Math.abs(transformed.x() - 3) < 1e-14 && transformed.y() == 7 &&
                    Math.abs(transformed.z() + 4) < 1e-14,
                "general quaternion native result");
        var original = ready(general.unrotate(transformed));
        require(Math.abs(original.x() - 5) < 1e-14 && original.y() == 7 &&
                    Math.abs(original.z()) < 1e-14,
                "general inverse");
        var quaternionQuarter = new Rotation.Quaternion(1, new Vec3(0, 1, 0));
        require(!quaternionQuarter.inspect().cardinal(), "no quaternion snapping to cardinal");
        for (var vector :
             new Vec3[] {new Vec3(Double.NaN, 0, 0), new Vec3(0, Double.POSITIVE_INFINITY, 0)}) {
            refused(IDENTITY.rotate(vector), Status.INVALID);
            refused(general.unrotate(vector), Status.INVALID);
        }
        for (var rotation : new Rotation[] {
                 new Rotation.Quaternion(0, ZERO), new Rotation.Quaternion(Double.NaN, ZERO),
                 new Rotation.Quaternion(1, new Vec3(0, Double.NEGATIVE_INFINITY, 0))}) {
            require(rotation.inspect().status() == Status.INVALID,
                    "invalid quaternion rejected natively");
            refused(rotation.rotate(ZERO), Status.INVALID);
        }
        refused(general.rotate(new Vec3(Double.MAX_VALUE, 0, Double.MAX_VALUE)),
                Status.NUMERIC_RANGE);
    }
    private static void wire() {
        require(RgnNative.rgnRotationCardinal() == 1 && RgnNative.rgnRotationQuaternion() == 2,
                "explicit representation tags");
        try (var arena = Arena.ofConfined()) {
            var input = RgnRotationInput.allocate(arena);
            var point = RgnVec3.allocate(arena);
            GeometryWire.write(point, new Vec3(1, 2, 3));
            var output = RgnVec3.allocate(arena);
            var flag = arena.allocate(ValueLayout.JAVA_INT);
            for (int bad = 0; bad < 8; ++bad) {
                RotationWire.write(input, IDENTITY);
                switch (bad) {
                case 1 -> RgnRotationInput.kind(input, 0);
                case 2 -> RgnRotationInput.x(input, 6);
                case 3 -> RgnRotationInput.scalar(input, 1);
                case 4 -> GeometryWire.write(RgnRotationInput.vector(input), new Vec3(1, 0, 0));
                case 5 -> RgnRotationInput.kind(input, -1);
                case 6 -> {
                    RotationWire.write(input, new Rotation.Quaternion(1, ZERO));
                    RgnRotationInput.x(input, RgnNative.rgnAxisNegativeX());
                }
                case 7 -> RgnRotationInput.z(input, RgnNative.rgnAxisNegativeZ());
                }
                var pointer = bad == 0 ? MemorySegment.NULL : input;
                flag.set(ValueLayout.JAVA_INT, 0, 123);
                require(RgnNative.rgnRotationInspect(pointer, flag) == RgnNative.rgnInvalid() &&
                            flag.get(ValueLayout.JAVA_INT, 0) == 0,
                        "invalid inspect clears flag");
                output.fill((byte)127);
                require(RgnNative.rgnRotationApply(pointer, point, 0, output) ==
                            RgnNative.rgnInvalid(),
                        "invalid wire apply");
                require(output.mismatch(RgnVec3.allocate(arena)) == -1,
                        "wire failure clears entire vector");
            }
            RotationWire.write(input, IDENTITY);
            output.fill((byte)127);
            require(RgnNative.rgnRotationApply(input, point, 2, output) == RgnNative.rgnInvalid() &&
                        output.mismatch(RgnVec3.allocate(arena)) == -1,
                    "invalid direction clears output");
            require(RgnNative.rgnRotationInspect(input, MemorySegment.NULL) ==
                        RgnNative.rgnInvalid(),
                    "null flag");
            require(RgnNative.rgnRotationApply(input, point, 0, MemorySegment.NULL) ==
                        RgnNative.rgnInvalid(),
                    "null output");
            RotationWire.write(input, new Rotation.Quaternion(2, new Vec3(0, 1, 0)));
            GeometryWire.write(point, new Vec3(Double.MAX_VALUE, 0, Double.MAX_VALUE));
            output.fill((byte)127);
            require(RgnNative.rgnRotationApply(input, point, 0, output) ==
                            RgnNative.rgnNumericRange() &&
                        output.mismatch(RgnVec3.allocate(arena)) == -1,
                    "overflow clears output");
        }
    }
    public static void main(String[] args) throws Exception {
        var library = Path.of(args[0]);
        Rotation.load(library);
        switch (args[1]) {
        case "axes" -> axes();
        case "values" -> values();
        case "wire" -> {
            FfmLibrary.load(Path.of(args[2]));
            wire();
        }
        case "placements" -> MixedContract.cardinalPlacements(MixedPlanner.load(library));
        default -> throw new IllegalArgumentException(args[1]);
        }
        System.out.println("PASS native rotation " + args[1]);
    }
}

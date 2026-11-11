// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.geometry;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.SegmentAllocator;
import java.lang.foreign.ValueLayout;
import java.util.Optional;
import rgn.geometry.Rotation;
import rgn.geometry.Rotation.Axis;
import rgn.geometry.PlacementRotation;
import rgn.geometry.Vec3;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnRotationInput;
import rgn.internal.ffm.RgnPlacementRotation;
import rgn.internal.ffm.RgnVec3;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.support.Status;

/** Fixed-size value transport. Native code owns all validation and rotation math. */
public final class RotationWire {
    private RotationWire() {}
    private static int axis(Axis value) {
        return switch (value) {
            case POSITIVE_X -> RgnNative.rgnAxisPositiveX();
            case NEGATIVE_X -> RgnNative.rgnAxisNegativeX();
            case POSITIVE_Y -> RgnNative.rgnAxisPositiveY();
            case NEGATIVE_Y -> RgnNative.rgnAxisNegativeY();
            case POSITIVE_Z -> RgnNative.rgnAxisPositiveZ();
            case NEGATIVE_Z -> RgnNative.rgnAxisNegativeZ();
        };
    }
    public static void write(MemorySegment output, Rotation value) {
        output.fill((byte)0);
        switch (value) {
        case Rotation.Cardinal cardinal -> {
            RgnRotationInput.kind(output, RgnNative.rgnRotationCardinal());
            RgnRotationInput.x(output, axis(cardinal.x()));
            RgnRotationInput.y(output, axis(cardinal.y()));
            RgnRotationInput.z(output, axis(cardinal.z()));
        }
        case Rotation.Quaternion quaternion -> {
            RgnRotationInput.kind(output, RgnNative.rgnRotationQuaternion());
            RgnRotationInput.scalar(output, quaternion.scalar());
            GeometryWire.write(RgnRotationInput.vector(output), quaternion.vector());
        }
        }
    }
    public static MemorySegment placement(SegmentAllocator allocator, PlacementRotation value) {
        var output = RgnPlacementRotation.allocate(allocator);
        write(RgnPlacementRotation.rotation(output), value.rotation());
        RgnPlacementRotation.maximumPositionError(output, value.maximumPositionError());
        RgnPlacementRotation.maximumVelocityError(output, value.maximumVelocityError());
        return output;
    }
    public static Rotation.Inspection inspect(Rotation value) {
        try (var call = Arena.ofConfined()) {
            var input = RgnRotationInput.allocate(call);
            write(input, value);
            var output = call.allocate(ValueLayout.JAVA_INT);
            var status = NativeStatus.decode(RgnNative.rgnRotationInspect(input, output));
            int cardinal = output.get(ValueLayout.JAVA_INT, 0);
            if (cardinal < 0 || cardinal > 1)
                throw new LinkageError("Invalid RGN cardinal flag");
            return new Rotation.Inspection(status, status == Status.READY && cardinal != 0);
        }
    }
    public static Rotation.Applied apply(Rotation value, Vec3 point, boolean inverse) {
        try (var call = Arena.ofConfined()) {
            var input = RgnRotationInput.allocate(call);
            write(input, value);
            var vector = RgnVec3.allocate(call);
            GeometryWire.write(vector, point);
            var output = RgnVec3.allocate(call);
            var status = NativeStatus.decode(
                RgnNative.rgnRotationApply(input, vector, inverse ? 1 : 0, output));
            return new Rotation.Applied(status, status == Status.READY
                                                    ? Optional.of(GeometryWire.point(output))
                                                    : Optional.empty());
        }
    }
}

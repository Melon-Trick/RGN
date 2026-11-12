// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.geometry;

import java.lang.foreign.MemorySegment;
import java.lang.foreign.SegmentAllocator;
import rgn.geometry.Rotation;
import rgn.geometry.Rotation.Axis;
import rgn.geometry.PlacementRotation;
import rgn.geometry.Vec3;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnRotationInput;
import rgn.internal.ffm.RgnPlacementRotation;
import rgn.internal.transport.GeometryWire;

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
}

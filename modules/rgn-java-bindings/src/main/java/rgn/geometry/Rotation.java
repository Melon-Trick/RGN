// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.geometry;

import java.io.IOException;
import java.nio.file.Path;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.runtime.NativeLibrary;
import rgn.internal.jni.geometry.NativeRotation;
import rgn.support.Status;

/** Immutable rotation declarations, interpreted and validated by the native geometry service.
 * Quaternion scale is not geometric scale. Cardinal declarations never pass through a matrix. */
public sealed interface Rotation permits Rotation.Cardinal, Rotation.Quaternion {
    enum Axis { POSITIVE_X, NEGATIVE_X, POSITIVE_Y, NEGATIVE_Y, POSITIVE_Z, NEGATIVE_Z }
    /** Parent directions of the positive local X, Y and Z axes, in that order.
     * Only the 24 right-handed signed permutations are valid. */
    record Cardinal(Axis x, Axis y, Axis z) implements Rotation {
        public Cardinal {
            Objects.requireNonNull(x);
            Objects.requireNonNull(y);
            Objects.requireNonNull(z);
        }
    }
    record Quaternion(double scalar, Vec3 vector) implements Rotation {
        public Quaternion { Objects.requireNonNull(vector); }
    }
    record Inspection(Status status, boolean cardinal) {}
    record Applied(Status status, Optional<Vec3> value) {}
    static void load(Path library) throws IOException { NativeLibrary.load(library); }
    default Inspection inspect() { return NativeRotation.inspect(this); }
    /** Finite-vector contract. Invalid input and numeric overflow expose no transformed value. */
    default Applied rotate(Vec3 vector) { return NativeRotation.apply(this, vector, false); }
    default Applied unrotate(Vec3 vector) { return NativeRotation.apply(this, vector, true); }
}

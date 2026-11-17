// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.regional;

import java.io.IOException;
import java.nio.file.Path;
import rgn.geometry.Vec3;
import rgn.internal.jni.navigation.regional.NativeRegionalWorld;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.MovementValidator;
import rgn.movement.MovementWorld;
import rgn.support.Revision;

/** Owner-thread validator shared by windows that can transfer to one authority.
 * Native routes require a world opened by these factories; another Java implementation
 * does not carry a compatible native handle.
 */
public interface RegionalWorld extends AutoCloseable {
    public static RegionalWorld open(Path library, Revision revision, Vec3 gravity,
        MovementValidator validator) throws IOException {
        NativeLibrary.load(library);
        return open(revision, gravity, validator);
    }

    /** Open the world with an explicit shared native memory limit. */
    public static RegionalWorld open(Path library, Revision revision, Vec3 gravity,
                                     MovementValidator validator, long maximumResidentBytes)
        throws IOException {
        NativeLibrary.load(library);
        return open(revision, gravity, validator, maximumResidentBytes);
    }

    /** Open with the RGN library already loaded. */
    public static RegionalWorld open(Revision revision, Vec3 gravity, MovementValidator validator) {
        return NativeRegionalWorld.open(revision, gravity, validator);
    }

    /** Bound the native allocations charged to this world across all dependent windows and plans.
     * The cap is independent of per-window loading limits and excludes fixed handles, Java and
     * host allocations. Closing a plan releases its charges once its dependencies are retired. */
    public static RegionalWorld open(Revision revision, Vec3 gravity, MovementValidator validator,
                                     long maximumResidentBytes) {
        return NativeRegionalWorld.open(revision, gravity, validator, maximumResidentBytes);
    }

    /** Load the RGN library and open a world backed by host observations. */
    public static RegionalWorld open(Path library, MovementWorld world, long maximumResidentBytes)
        throws IOException {
        NativeLibrary.load(library);
        return open(world, maximumResidentBytes);
    }

    /** Open on the current thread with the RGN library already loaded.
     * Retains the host and may read its metadata several times per native operation.
     * Publish host changes between calls and keep metadata stable during each call.
     * All dependent windows and plans share the resident byte cap described by the
     * fixed-world factory.
     */
    public static RegionalWorld open(MovementWorld world, long maximumResidentBytes) {
        return NativeRegionalWorld.open(world, maximumResidentBytes);
    }

    /** Current native bytes charged to this open world across its dependent windows and plans.
     * Read on the owner thread outside host callbacks. Excludes fixed controls and allocations
     * by the host and JVM. This read leaves the work and memory grants unchanged.
     * @throws UnsupportedOperationException if the world has no native residency counter
     */
    public default long residentBytes() {
        throw new UnsupportedOperationException("Regional residency requires an RGN world");
    }

    /** Close dependent guides and plans first, so they can release the retained host. */
    @Override public void close();
}

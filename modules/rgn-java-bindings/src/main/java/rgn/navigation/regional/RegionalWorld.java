// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.regional;

import java.io.IOException;
import java.nio.file.Path;
import rgn.geometry.Vec3;
import rgn.internal.jni.navigation.regional.NativeRegionalWorld;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.MovementValidator;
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

    /** Native plans retain the validator. Close them before closing the world. */
    public void close();
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.regional;

import java.io.IOException;
import java.nio.file.Path;
import rgn.geometry.Vec3;
import rgn.internal.runtime.regional.NativeRegionalWorld;
import rgn.movement.MovementValidator;
import rgn.support.Revision;

/** Owner-thread validator shared by windows that can transfer to one authority.
 * Native routes require a world opened by these factories; another Java implementation
 * does not carry a compatible native handle.
 */
public interface RegionalWorld extends AutoCloseable {
    public static RegionalWorld open(Path library, Revision revision, Vec3 gravity,
        MovementValidator validator) throws IOException {
        return NativeRegionalWorld.open(library, revision, gravity, validator);
    }

    /** Open with the RGN library already loaded. */
    public static RegionalWorld open(Revision revision, Vec3 gravity, MovementValidator validator) {
        return NativeRegionalWorld.open(revision, gravity, validator);
    }

    /** Native plans retain the validator. Close them before closing the world. */
    public void close();
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport;

import java.io.IOException;
import java.nio.file.Path;
import rgn.internal.ffm.RgnNative;

/** Loads and checks the single C library used by a direct FFM contract process. */
public final class FfmLibrary {
    private FfmLibrary() {}

    public static void load(Path path) throws IOException {
        System.load(path.toRealPath().toString());
        if (RgnNative.rgnAbiVersion() != RgnNative.rgnAbiCurrent())
            throw new LinkageError("Unsupported RGN C ABI");
    }
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime;

import java.io.IOException;
import java.nio.file.Path;
import rgn.internal.ffm.RgnNative;

/** Internal class-loader-local native library owner. Not a supported public API. */
public final class NativeLibrary {
    private static Path library;
    private NativeLibrary() {}

    public static synchronized void load(Path path) throws IOException {
        var resolved = path.toRealPath();
        if (library == null) {
            System.load(resolved.toString());
            library = resolved;
        } else if (!library.equals(resolved)) {
            throw new IllegalStateException("Another RGN native library is already loaded");
        }
        if (RgnNative.rgnAbiVersion() != RgnNative.rgnAbiCurrent()) {
            throw new LinkageError("Unsupported RGN native ABI");
        }
    }
}

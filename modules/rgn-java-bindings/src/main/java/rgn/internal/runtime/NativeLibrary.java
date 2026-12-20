// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime;

import java.io.IOException;
import java.nio.file.Path;
import java.lang.annotation.Native;

/** Internal class-loader-local native library owner. Not a supported public API. */
public final class NativeLibrary {
    @Native private static final int JNI_REVISION = 130;
    private static Path library;
    private NativeLibrary() {}

    public static boolean bundledAvailable() {
        return BundledLibrary.available();
    }

    public static synchronized Path loadBundled(Path directory) throws IOException {
        return BundledLibrary.load(directory, library);
    }

    public static synchronized void load(Path path) throws IOException {
        var resolved = path.toRealPath();
        if (library == null) {
            System.load(resolved.toString());
            library = resolved;
        } else if (!library.equals(resolved)) {
            throw new IllegalStateException("Another RGN native library is already loaded");
        }
        try {
            if (jniRevision() != JNI_REVISION)
                throw new LinkageError("Unsupported RGN native ABI");
        } catch (UnsatisfiedLinkError error) {
            throw new LinkageError("Unsupported RGN native ABI", error);
        }
    }
    private static native int jniRevision();
}

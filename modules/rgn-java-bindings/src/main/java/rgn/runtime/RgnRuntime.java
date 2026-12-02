// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.runtime;

import java.io.IOException;
import java.nio.file.Path;
import java.util.Objects;
import rgn.internal.runtime.NativeLibrary;

/** Bootstrap for applications that distribute the RGN bindings with embedded JNI images. */
public final class RgnRuntime {
    private RgnRuntime() {}

    /** Reports whether this JAR embeds an image for the operating system and JVM architecture. */
    public static boolean bundledAvailable() {
        return NativeLibrary.bundledAvailable();
    }

    /**
     * Loads the image for this JVM once and returns the path accepted by the RGN planner factories.
     * The application provides a writable directory dedicated to native images. Keep its contents
     * for reuse between launches and stop other JVMs using the directory before replacing the image.
     * A full application restart picks up a replacement JAR.
     */
    public static Path loadBundled(Path nativeDirectory) throws IOException {
        return NativeLibrary.loadBundled(Objects.requireNonNull(nativeDirectory));
    }
}

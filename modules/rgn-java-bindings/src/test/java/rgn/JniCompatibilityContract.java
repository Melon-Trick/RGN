// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.reflect.InvocationTargetException;
import java.net.URL;
import java.net.URLClassLoader;
import java.nio.file.Path;
import rgn.internal.runtime.NativeLibrary;

/** Actual loader accepts the current library and refuses an older JNI generation before C ABI. */
public final class JniCompatibilityContract {
    public static void main(String[] args) throws Exception {
        Path incompatible = Path.of(args[0]);
        Path current = Path.of(args[1]);
        NativeLibrary.load(current);
        URL jar = NativeLibrary.class.getProtectionDomain().getCodeSource().getLocation();
        try (var loader =
                 new URLClassLoader(new URL[] {jar}, ClassLoader.getPlatformClassLoader())) {
            var library = loader.loadClass(NativeLibrary.class.getName());
            var load = library.getMethod("load", Path.class);
            for (int attempt = 0; attempt < 2; ++attempt) {
                try {
                    load.invoke(null, incompatible);
                    throw new AssertionError("Older JNI revision accepted");
                } catch (InvocationTargetException error) {
                    if (!(error.getCause() instanceof LinkageError mismatch) ||
                        mismatch.getCause() != null ||
                        !"Unsupported RGN native ABI".equals(mismatch.getMessage()))
                        throw new AssertionError("Expected early JNI mismatch, before C ABI",
                                                 error.getCause());
                }
            }
        }
        NativeLibrary.load(current);
        System.out.println(
            "JNI compatibility: current accepted, older revision refused before C ABI");
    }
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.reflect.InvocationTargetException;
import java.net.URL;
import java.net.URLClassLoader;
import java.nio.file.Path;
import rgn.internal.runtime.NativeLibrary;

/** Verifies revision checks using a separate class loader per incompatible library. */
public final class JniCompatibilityContract {
    public static void main(String[] args) throws Exception {
        Path current = Path.of(args[2]);
        NativeLibrary.load(current);
        reject(Path.of(args[0]), false);
        reject(Path.of(args[1]), true);
        NativeLibrary.load(current);
        System.out.println(
            "JNI compatibility: current accepted, old and missing revisions refused");
    }

    private static void reject(Path incompatible, boolean missingRevision) throws Exception {
        URL jar = NativeLibrary.class.getProtectionDomain().getCodeSource().getLocation();
        try (var loader =
                 new URLClassLoader(new URL[] {jar}, ClassLoader.getPlatformClassLoader())) {
            var library = loader.loadClass(NativeLibrary.class.getName());
            var load = library.getMethod("load", Path.class);
            for (int attempt = 0; attempt < 2; ++attempt) {
                try {
                    load.invoke(null, incompatible);
                    throw new AssertionError("Incompatible JNI library accepted: " + incompatible);
                } catch (InvocationTargetException error) {
                    if (!(error.getCause() instanceof LinkageError mismatch) ||
                        (missingRevision ? !(mismatch.getCause() instanceof UnsatisfiedLinkError)
                                         : mismatch.getCause() != null) ||
                        !"Unsupported RGN native ABI".equals(mismatch.getMessage()))
                        throw new AssertionError("Expected JNI revision refusal: " + incompatible,
                                                 error.getCause());
                }
            }
        }
    }
}

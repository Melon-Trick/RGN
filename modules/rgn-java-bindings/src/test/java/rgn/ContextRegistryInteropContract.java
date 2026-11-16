// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import rgn.internal.runtime.NativeLibrary;
import rgn.internal.runtime.search.NativeSearchRegistry;
import rgn.internal.transport.FfmLibrary;
import rgn.navigation.search.SearchRegistry;

/** A real C registry can neither be borrowed nor used by a JNI context. */
public final class ContextRegistryInteropContract {
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        FfmLibrary.load(Path.of(args[2]));
        var limits = new SearchRegistry.Limits(16, 4096, 1_000_000, 1_048_576, 1_048_576, 16);
        try (var registry = NativeSearchRegistry.create(limits).registry().orElseThrow()) {
            JniPublicContextContract.refusesForeignRegistry(registry);
        }
        System.out.println("PASS JNI context rejects a C registry before calling the host");
    }
}

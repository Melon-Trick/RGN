// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import rgn.runtime.RgnRuntime;

/** Exercise the same embedded image and public entry point used by a Java host. */
public final class BundledBindingContract {
    private BundledBindingContract() {}

    public static void main(String[] args) throws Exception {
        var cache = Path.of(args[0]);
        if (args.length == 1) {
            try {
                RgnRuntime.loadBundled(cache);
                throw new AssertionError("A missing native image must fail");
            } catch (IOException expected) {
                if (!expected.getMessage().startsWith("RGN native image missing") || Files.exists(cache))
                    throw new AssertionError("Missing images must fail before writing files", expected);
            }
            return;
        }

        var expected = Path.of(args[1]);
        var target = cache.resolve(args[2]).resolve(expected.getFileName());
        Files.createDirectories(target.getParent());
        Files.writeString(target, "stale native image");
        var loaded = RgnRuntime.loadBundled(cache);
        if (!loaded.equals(target.toRealPath()) || Files.mismatch(expected, loaded) != -1 ||
            !RgnRuntime.loadBundled(cache).equals(loaded) ||
            Files.exists(loaded.resolveSibling(loaded.getFileName() + ".tmp")))
            throw new AssertionError("Bundled JNI must replace stale bytes, reuse the loaded image and clean staging");

        var library = new String[] {loaded.toString()};
        GroundContract.main(library);
        VolumeContract.main(library);
        JniMissionRobotContract.main(new String[] {loaded.toString(), "journey"});
        System.out.println("PASS bundled JNI image, replacement, idempotence, Ground, Volume and Robot");
    }
}

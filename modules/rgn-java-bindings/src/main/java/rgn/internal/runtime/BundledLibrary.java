// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime;

import java.io.IOException;
import java.nio.channels.FileChannel;
import java.nio.channels.OverlappingFileLockException;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.Path;
import java.nio.file.StandardCopyOption;
import java.nio.file.StandardOpenOption;

/** Select and install the bundled image under the application's owned directory. */
final class BundledLibrary {
    private static final String RESOURCE_DIRECTORY = "/META-INF/rgn/native/";

    private BundledLibrary() {}

    static boolean available() {
        try {
            return BundledLibrary.class.getResource(resource(Platform.current())) != null;
        } catch (IOException unsupportedPlatform) {
            return false;
        }
    }

    private static String resource(Platform platform) {
        return RESOURCE_DIRECTORY + platform.classifier() + "/" + platform.fileName();
    }

    static Path load(Path directory, Path loaded) throws IOException {
        var platform = Platform.current();
        try (var image = BundledLibrary.class.getResourceAsStream(resource(platform))) {
            if (image == null)
                throw new IOException("RGN native image missing for " + platform.classifier());
            var targetDirectory = Files.createDirectories(directory.resolve(platform.classifier())).toRealPath();
            var target = targetDirectory.resolve(platform.fileName());
            if (loaded != null) {
                NativeLibrary.load(target);
                return target;
            }
            var staged = targetDirectory.resolve(platform.fileName() + ".tmp");
            try (var lockFile = FileChannel.open(targetDirectory.resolve("install.lock"),
                     StandardOpenOption.CREATE, StandardOpenOption.WRITE, LinkOption.NOFOLLOW_LINKS);
                 var lock = lockFile.lock()) {
                if (Files.exists(target, LinkOption.NOFOLLOW_LINKS) &&
                    !Files.isRegularFile(target, LinkOption.NOFOLLOW_LINKS))
                    throw new IOException("RGN native destination is not a regular file: " + target);
                try {
                    // O(B) time and bounded buffers for a B-byte image. One staging file per
                    // platform bounds temporary disk to B bytes, even after an interrupted run.
                    Files.copy(image, staged, StandardCopyOption.REPLACE_EXISTING);
                    if (!Files.exists(target) || Files.mismatch(staged, target) != -1)
                        Files.move(staged, target, StandardCopyOption.ATOMIC_MOVE,
                            StandardCopyOption.REPLACE_EXISTING);
                    NativeLibrary.load(target);
                } finally {
                    Files.deleteIfExists(staged);
                }
            } catch (OverlappingFileLockException error) {
                throw new IOException("RGN native directory is already being installed: " + targetDirectory, error);
            }
            return target;
        }
    }

    private record Platform(String classifier, String fileName) {
        static Platform current() throws IOException {
            var architecture = switch (System.getProperty("os.arch")) {
                case "amd64", "x86_64", "x64" -> "x64";
                case "arm64", "aarch64" -> "arm64";
                default -> throw new IOException("Unsupported RGN JVM architecture: " + System.getProperty("os.arch"));
            };
            var system = System.getProperty("os.name");
            if (system.startsWith("Windows")) return new Platform("windows-" + architecture, "rgn_java.dll");
            if (system.startsWith("Mac")) return new Platform("macos-" + architecture, "librgn_java.dylib");
            if (system.equals("Linux")) return new Platform("linux-" + architecture, "librgn_java.so");
            throw new IOException("Unsupported RGN operating system: " + system);
        }
    }
}

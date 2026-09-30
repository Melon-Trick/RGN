package fr.vriege.beyondthestar.internal.framework.loading;

import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;

public final class NativeLibraryLoader {
    private static final String PROPERTY = "beyondthestars.native.library";
    private static final String ENVIRONMENT = "BEYOND_THE_STARS_NATIVE_LIBRARY";

    private NativeLibraryLoader() {}

    @SuppressWarnings("restricted") // The SDK's explicit native boundary; callers still opt in at launch.
    public static Path load(Path requested) {
        Path library = canonical(requested);
        if (!Files.isRegularFile(library)) {
            throw new IllegalArgumentException("native library does not exist: " + library);
        }
        System.load(library.toString());
        return library;
    }

    public static Path loadDefault() {
        List<Path> candidates = new ArrayList<>();
        addConfigured(candidates, System.getProperty(PROPERTY));
        addConfigured(candidates, System.getenv(ENVIRONMENT));

        Path root = Path.of("").toAbsolutePath();
        for (String name : libraryNames()) {
            candidates.add(root.resolve(name));
            candidates.add(root.resolve("native").resolve(name));
            candidates.add(root.resolve("build/native-dev/native").resolve(name));
            candidates.add(root.resolve("build/native-minimal/native").resolve(name));
            candidates.add(root.resolve("build/Windows/native-dev/native").resolve(name));
            candidates.add(root.resolve("build/Windows/ide-dev/native").resolve(name));
        }
        for (Path candidate : candidates) {
            if (Files.isRegularFile(candidate)) {
                return load(candidate);
            }
        }
        throw new IllegalStateException("BeyondTheStars native library was not found. Set -D" + PROPERTY
                + "=<absolute path> or " + ENVIRONMENT + ". Searched: " + candidates);
    }

    private static void addConfigured(List<Path> candidates, String value) {
        if (value != null && !value.isBlank()) {
            candidates.add(Path.of(value));
        }
    }

    private static List<String> libraryNames() {
        if (System.getProperty("os.name").toLowerCase().contains("win")) {
            return List.of("beyond_the_stars_c.dll", "libbeyond_the_stars_c.dll");
        }
        if (System.getProperty("os.name").toLowerCase().contains("mac")) {
            return List.of("libbeyond_the_stars_c.dylib");
        }
        return List.of("libbeyond_the_stars_c.so", "libbeyond_the_stars_c.so.1");
    }

    private static Path canonical(Path path) {
        try {
            return path.toAbsolutePath().normalize().toRealPath();
        } catch (IOException exception) {
            return path.toAbsolutePath().normalize();
        }
    }
}

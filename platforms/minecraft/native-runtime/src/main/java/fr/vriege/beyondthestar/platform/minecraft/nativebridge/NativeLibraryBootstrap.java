package fr.vriege.beyondthestar.platform.minecraft.nativebridge;

import fr.vriege.beyondthestar.BeyondTheStars;
import java.nio.file.Path;

/** Resolves the native SDK using the same explicit-first policy in development and production. */
public final class NativeLibraryBootstrap {
    public static final String LIBRARY_PROPERTY = "beyondthestars.minecraft.native.library";
    public static final String LIBRARY_ENVIRONMENT = "BEYOND_THE_STARS_MINECRAFT_NATIVE_LIBRARY";

    private NativeLibraryBootstrap() {}

    public static BeyondTheStars load() {
        String configured = System.getProperty(LIBRARY_PROPERTY);
        if (configured == null || configured.isBlank()) {
            configured = System.getenv(LIBRARY_ENVIRONMENT);
        }
        return configured == null || configured.isBlank()
            ? BeyondTheStars.loadDefault()
            : BeyondTheStars.load(Path.of(configured));
    }
}

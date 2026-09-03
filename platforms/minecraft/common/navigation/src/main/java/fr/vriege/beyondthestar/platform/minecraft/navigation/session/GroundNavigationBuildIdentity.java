package fr.vriege.beyondthestar.platform.minecraft.navigation.session;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingConfig;
import java.util.Arrays;
import java.util.Objects;

/** Immutable identity of every input that affects one native Ground build. */
record GroundNavigationBuildIdentity(
        Bounds3 bounds,
        GroundNavigationConfig config,
        GroundStreamingConfig streamingConfig,
        int coordinateCount,
        long fingerprint) {
    private static final long FINGERPRINT_OFFSET = 0xCBF29CE484222325L;
    private static final long FINGERPRINT_PRIME = 0x100000001B3L;

    GroundNavigationBuildIdentity {
        Objects.requireNonNull(bounds, "bounds");
        Objects.requireNonNull(config, "config");
        Objects.requireNonNull(streamingConfig, "streamingConfig");
        if (coordinateCount <= 0 || coordinateCount % 9 != 0) {
            throw new IllegalArgumentException("coordinate count must contain complete triangles");
        }
    }

    static GroundNavigationBuildIdentity capture(
            float[] triangles, Bounds3 bounds, GroundNavigationConfig config, GroundStreamingConfig streamingConfig) {
        Objects.requireNonNull(triangles, "triangles");
        long hash = FINGERPRINT_OFFSET;
        for (float coordinate : triangles) {
            hash ^= Integer.toUnsignedLong(Float.floatToIntBits(coordinate));
            hash *= FINGERPRINT_PRIME;
        }
        return new GroundNavigationBuildIdentity(bounds, config, streamingConfig, triangles.length, hash);
    }

    boolean matches(GroundNavigationBuildIdentity candidate, float[] retainedTriangles, float[] candidateTriangles) {
        return equals(candidate) && Arrays.equals(retainedTriangles, candidateTriangles);
    }
}

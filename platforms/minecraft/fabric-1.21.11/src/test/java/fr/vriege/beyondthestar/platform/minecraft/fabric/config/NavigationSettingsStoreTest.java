package fr.vriege.beyondthestar.platform.minecraft.fabric.config;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.nio.file.Files;
import java.nio.file.Path;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

final class NavigationSettingsStoreTest {
    @Test
    void createsACompleteDefaultConfiguration(@TempDir Path directory) throws Exception {
        Path path = directory.resolve("navigation.properties");

        NavigationSettingsStore.LoadResult result = NavigationSettingsStore.loadOrCreate(path);

        assertTrue(Files.isRegularFile(path));
        assertTrue(result.warnings().isEmpty());
        assertEquals(250_000, result.settings().capture().maximumTriangles());
        assertTrue(Files.readString(path).contains("ground.maximum-generated-links=8192"));
    }

    @Test
    void appliesValidOverridesAndBoundsInvalidValues(@TempDir Path directory) throws Exception {
        Path path = directory.resolve("navigation.properties");
        Files.writeString(
                path,
                "capture.maximum-triangles=500000\n"
                        + "ground.maximum-triangles=500000\n"
                        + "ground.cell-size=0.2\n"
                        + "capture.blocks-per-tick=not-a-number\n");

        NavigationSettingsStore.LoadResult result = NavigationSettingsStore.loadOrCreate(path);

        assertEquals(500_000, result.settings().capture().maximumTriangles());
        assertEquals(500_000L, result.settings().groundMesh().maximumTriangles());
        assertEquals(0.2F, result.settings().groundMesh().cellSize());
        assertEquals(30_000, result.settings().capture().blocksPerTick());
        assertFalse(result.warnings().isEmpty());
    }
}

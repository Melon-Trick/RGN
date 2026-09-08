package fr.vriege.beyondthestar.platform.minecraft.fabric.config;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

import fr.vriege.beyondthestar.platform.minecraft.contract.config.MinecraftNavigationSettings;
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
        assertEquals(0.10F, result.settings().groundMesh().cellSize());
        assertEquals(2.5F, result.settings().following().lookAheadDistance());
        assertEquals(8, result.settings().streaming().maximumCachedRegions());
        assertTrue(Files.readString(path).contains("ground.maximum-generated-links=8192"));
        assertTrue(Files.readString(path).contains("following.look-ahead-distance=2.5"));
        assertTrue(Files.readString(path).contains("streaming.maximum-cached-regions=8"));
    }

    @Test
    void appliesValidOverridesAndBoundsInvalidValues(@TempDir Path directory) throws Exception {
        Path path = directory.resolve("navigation.properties");
        Files.writeString(
                path,
                "capture.maximum-triangles=500000\n"
                        + "ground.maximum-triangles=500000\n"
                        + "ground.cell-size=0.2\n"
                        + "preview.sample-distance=0.125\n"
                        + "preview.maximum-points=256\n"
                        + "capture.blocks-per-tick=not-a-number\n");

        NavigationSettingsStore.LoadResult result = NavigationSettingsStore.loadOrCreate(path);

        assertEquals(500_000, result.settings().capture().maximumTriangles());
        assertEquals(500_000L, result.settings().groundMesh().maximumTriangles());
        assertEquals(0.2F, result.settings().groundMesh().cellSize());
        assertEquals(
                new MinecraftNavigationSettings.Preview(0.125F, 256),
                result.settings().preview());
        assertEquals(30_000, result.settings().capture().blocksPerTick());
        assertFalse(result.warnings().isEmpty());
    }

    @Test
    void migratesFormerDevelopmentDefaultsButPreservesExplicitOverrides(@TempDir Path directory) throws Exception {
        Path path = directory.resolve("navigation.properties");
        Files.writeString(
                path,
                "schema-version=2\n"
                        + "capture.maximum-triangles=250000\n"
                        + "capture.vertical-margin-blocks=32\n"
                        + "ground.cell-size=0.1\n"
                        + "ground.maximum-triangles=4000000\n"
                        + "ground.maximum-cell-count=12000000\n"
                        + "ground.maximum-generated-links=8192\n"
                        + "query.maximum-path-polygons=8192\n"
                        + "query.maximum-straight-path-points=2048\n"
                        + "query.maximum-expanded-nodes=250000\n"
                        + "agent.maximum-speed=4.0\n"
                        + "query.smoothing-iterations=7\n");

        NavigationSettingsStore.LoadResult result = NavigationSettingsStore.loadOrCreate(path);

        assertEquals(250_000, result.settings().capture().maximumTriangles());
        assertEquals(0.10F, result.settings().groundMesh().cellSize());
        assertEquals(8_192L, result.settings().groundMesh().maximumGeneratedLinks());
        assertEquals(7, result.settings().query().smoothingIterations());
        assertTrue(result.warnings().stream().anyMatch(message -> message.contains("migrated")));
        assertTrue(Files.readString(path).contains("schema-version=7"));
    }

    @Test
    void restoresBudgetsReducedBySchemaThree(@TempDir Path directory) throws Exception {
        Path path = directory.resolve("navigation.properties");
        Files.writeString(
                path,
                "schema-version=3\n"
                        + "capture.maximum-triangles=200000\n"
                        + "capture.vertical-margin-blocks=24\n"
                        + "ground.cell-size=0.25\n"
                        + "ground.maximum-triangles=200000\n"
                        + "ground.maximum-cell-count=2000000\n"
                        + "ground.maximum-generated-links=2048\n"
                        + "query.maximum-path-polygons=4096\n"
                        + "query.maximum-straight-path-points=1024\n"
                        + "query.maximum-expanded-nodes=100000\n");

        NavigationSettingsStore.LoadResult result = NavigationSettingsStore.loadOrCreate(path);

        assertEquals(250_000, result.settings().capture().maximumTriangles());
        assertEquals(4_000_000L, result.settings().groundMesh().maximumTriangles());
        assertEquals(12_000_000L, result.settings().groundMesh().maximumCellCount());
        assertEquals(8_192L, result.settings().groundMesh().maximumGeneratedLinks());
        assertEquals(8_192L, result.settings().query().maximumPathPolygons());
        assertEquals(2_048L, result.settings().query().maximumStraightPathPoints());
        assertEquals(250_000L, result.settings().query().maximumExpandedNodes());
        assertTrue(Files.readString(path).contains("schema-version=7"));
    }
}

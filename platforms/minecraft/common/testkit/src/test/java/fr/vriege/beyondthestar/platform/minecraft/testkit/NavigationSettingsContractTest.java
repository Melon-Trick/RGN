package fr.vriege.beyondthestar.platform.minecraft.testkit;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertInstanceOf;
import static org.junit.jupiter.api.Assertions.assertThrows;

import fr.vriege.beyondthestar.platform.minecraft.contract.config.MinecraftNavigationSettings;
import java.lang.reflect.Constructor;
import java.lang.reflect.InvocationTargetException;
import java.lang.reflect.RecordComponent;
import java.util.Arrays;
import org.junit.jupiter.api.Test;

final class NavigationSettingsContractTest {
    private record Bounds(Object example, String field, long minimum, long maximum, String key) {}

    @Test
    void everyIntegerSettingKeepsInclusiveBoundsAndExactDiagnostics() throws ReflectiveOperationException {
        var defaults = MinecraftNavigationSettings.defaults();
        Bounds[] bounds = {
            new Bounds(defaults.preview(), "maximumPoints", 2, 65_536, "preview.maximum-points"),
            new Bounds(defaults.capture(), "blocksPerTick", 1_000, 1_000_000, "capture.blocks-per-tick"),
            new Bounds(defaults.capture(), "maximumRouteChunks", 1, 64, "capture.maximum-route-chunks"),
            new Bounds(defaults.capture(), "maximumTriangles", 10_000, 4_000_000, "capture.maximum-triangles"),
            new Bounds(defaults.capture(), "corridorPaddingChunks", 0, 8, "capture.corridor-padding-chunks"),
            new Bounds(defaults.capture(), "verticalMarginBlocks", 4, 384, "capture.vertical-margin-blocks"),
            new Bounds(defaults.groundMesh(), "minimumRegionSize", 0, 1_000_000, "ground.minimum-region-size"),
            new Bounds(defaults.groundMesh(), "mergedRegionSize", 0, 1_000_000, "ground.merged-region-size"),
            new Bounds(
                    defaults.groundMesh(), "maximumVerticesPerPolygon", 3, 12, "ground.maximum-vertices-per-polygon"),
            new Bounds(defaults.groundMesh(), "spanMergeThreshold", 0, 256, "ground.span-merge-threshold"),
            new Bounds(defaults.groundMesh(), "maximumTriangles", 10_000, 16_000_000, "ground.maximum-triangles"),
            new Bounds(defaults.groundMesh(), "maximumCellCount", 100_000, 64_000_000, "ground.maximum-cell-count"),
            new Bounds(defaults.groundMesh(), "maximumGeneratedLinks", 0, 1_000_000, "ground.maximum-generated-links"),
            new Bounds(defaults.query(), "maximumPathPolygons", 64, 1_000_000, "query.maximum-path-polygons"),
            new Bounds(
                    defaults.query(), "maximumStraightPathPoints", 64, 1_000_000, "query.maximum-straight-path-points"),
            new Bounds(defaults.query(), "smoothingIterations", 0, 64, "query.smoothing-iterations"),
            new Bounds(defaults.query(), "maximumExpandedNodes", 1, 1_000_000_000, "query.maximum-expanded-nodes"),
            new Bounds(defaults.streaming(), "maximumCachedRegions", 1, 64, "streaming.maximum-cached-regions"),
            new Bounds(defaults.recovery(), "maximumAttempts", 0, 32, "recovery.maximum-attempts")
        };
        int accepted = 0;
        int rejected = 0;
        for (Bounds bound : bounds) {
            RecordComponent[] fields = bound.example().getClass().getRecordComponents();
            Constructor<?> constructor = bound.example()
                    .getClass()
                    .getConstructor(
                            Arrays.stream(fields).map(RecordComponent::getType).toArray(Class<?>[]::new));
            Object[] values = new Object[fields.length];
            int selected = -1;
            for (int index = 0; index < fields.length; index++) {
                values[index] = fields[index].getAccessor().invoke(bound.example());
                if (fields[index].getName().equals(bound.field())) {
                    selected = index;
                }
            }
            RecordComponent field = fields[selected];
            boolean narrow = field.getType() == int.class;
            for (long value : new long[] {bound.minimum(), bound.minimum() + 1, bound.maximum() - 1, bound.maximum()}) {
                values[selected] = boxed(narrow, value);
                assertEquals(values[selected], field.getAccessor().invoke(constructor.newInstance(values)));
                accepted++;
            }
            for (long value : new long[] {
                bound.minimum() - 1,
                bound.maximum() + 1,
                narrow ? Integer.MIN_VALUE : Long.MIN_VALUE,
                narrow ? Integer.MAX_VALUE : Long.MAX_VALUE
            }) {
                values[selected] = boxed(narrow, value);
                var failure = assertThrows(InvocationTargetException.class, () -> constructor.newInstance(values));
                var cause = assertInstanceOf(IllegalArgumentException.class, failure.getCause());
                assertEquals(
                        bound.key() + " must be in [" + bound.minimum() + ", " + bound.maximum() + "]",
                        cause.getMessage());
                rejected++;
            }
        }
        assertEquals(19, bounds.length);
        assertEquals(76, accepted);
        assertEquals(76, rejected);
    }

    private static Object boxed(boolean narrow, long value) {
        if (narrow) {
            return Integer.valueOf(Math.toIntExact(value));
        }
        return Long.valueOf(value);
    }

    @Test
    void retainsFloatValidationAndConstructorFailureOrder() {
        assertEquals(
                "capture.blocks-per-tick must be in [1000, 1000000]",
                assertThrows(
                                IllegalArgumentException.class,
                                () -> new MinecraftNavigationSettings.Capture(0, 0, 0, -1, 0))
                        .getMessage());
        assertEquals(
                "query.maximum-path-polygons must be in [64, 1000000]",
                assertThrows(
                                IllegalArgumentException.class,
                                () -> new MinecraftNavigationSettings.Query(0, 0, Float.NaN, -1, -1, 0))
                        .getMessage());
        for (float value : new float[] {Float.NaN, Float.NEGATIVE_INFINITY, Float.POSITIVE_INFINITY, -0.0F}) {
            assertEquals(
                    "preview.sample-distance must be finite and in [0.01, 4.0]",
                    assertThrows(
                                    IllegalArgumentException.class,
                                    () -> new MinecraftNavigationSettings.Preview(value, 0))
                            .getMessage());
        }
    }
}

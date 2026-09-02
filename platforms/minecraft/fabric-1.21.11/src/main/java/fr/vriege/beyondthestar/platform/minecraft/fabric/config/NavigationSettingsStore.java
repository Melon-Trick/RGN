package fr.vriege.beyondthestar.platform.minecraft.fabric.config;

import fr.vriege.beyondthestar.platform.minecraft.contract.config.MinecraftNavigationSettings;
import java.io.BufferedReader;
import java.io.BufferedWriter;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.AtomicMoveNotSupportedException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.StandardCopyOption;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.Properties;

/** Loads the user-owned navigation policy and creates a documented default file on first run. */
public final class NavigationSettingsStore {
    private NavigationSettingsStore() {}

    public static LoadResult loadOrCreate(Path path) throws IOException {
        if (Files.notExists(path)) {
            writeDefaults(path, MinecraftNavigationSettings.defaults());
        }
        Properties source = new Properties();
        try (BufferedReader reader = Files.newBufferedReader(path, StandardCharsets.UTF_8)) {
            source.load(reader);
        }
        TypedProperties values = new TypedProperties(source);
        values.integer(
                "schema-version",
                MinecraftNavigationSettings.SCHEMA_VERSION,
                MinecraftNavigationSettings.SCHEMA_VERSION,
                MinecraftNavigationSettings.SCHEMA_VERSION);
        MinecraftNavigationSettings defaults = MinecraftNavigationSettings.defaults();
        MinecraftNavigationSettings.Capture capture = capture(values, defaults.capture());
        MinecraftNavigationSettings.GroundMesh ground = ground(values, defaults.groundMesh());
        List<String> warnings = new ArrayList<>(values.warnings());
        if (ground.maximumTriangles() < capture.maximumTriangles()) {
            warnings.add(
                    "ground.maximum-triangles is below capture.maximum-triangles; using " + capture.maximumTriangles());
            ground = new MinecraftNavigationSettings.GroundMesh(
                    ground.cellSize(),
                    ground.cellHeight(),
                    ground.maximumWalkableSlopeDegrees(),
                    ground.maximumEdgeLength(),
                    ground.maximumEdgeError(),
                    ground.minimumRegionSize(),
                    ground.mergedRegionSize(),
                    ground.maximumVerticesPerPolygon(),
                    ground.detailSampleDistance(),
                    ground.detailSampleMaximumError(),
                    ground.spanMergeThreshold(),
                    capture.maximumTriangles(),
                    ground.maximumCellCount(),
                    ground.maximumGeneratedLinks());
        }
        MinecraftNavigationSettings settings = new MinecraftNavigationSettings(
                capture,
                ground,
                query(values, defaults.query()),
                agent(values, defaults.agent()),
                recovery(values, defaults.recovery()));
        return new LoadResult(path.toAbsolutePath().normalize(), settings, warnings);
    }

    private static MinecraftNavigationSettings.Capture capture(
            TypedProperties values, MinecraftNavigationSettings.Capture defaults) {
        return new MinecraftNavigationSettings.Capture(
                values.integer("capture.blocks-per-tick", defaults.blocksPerTick(), 1_000, 1_000_000),
                values.integer("capture.maximum-route-chunks", defaults.maximumRouteChunks(), 1, 64),
                values.integer("capture.maximum-triangles", defaults.maximumTriangles(), 10_000, 4_000_000),
                values.integer("capture.corridor-padding-chunks", defaults.corridorPaddingChunks(), 0, 8),
                values.integer("capture.vertical-margin-blocks", defaults.verticalMarginBlocks(), 4, 384));
    }

    private static MinecraftNavigationSettings.GroundMesh ground(
            TypedProperties values, MinecraftNavigationSettings.GroundMesh defaults) {
        return new MinecraftNavigationSettings.GroundMesh(
                values.decimal("ground.cell-size", defaults.cellSize(), 0.05F, 1.0F),
                values.decimal("ground.cell-height", defaults.cellHeight(), 0.025F, 1.0F),
                values.decimal(
                        "ground.maximum-walkable-slope-degrees", defaults.maximumWalkableSlopeDegrees(), 0.0F, 90.0F),
                values.decimal("ground.maximum-edge-length", defaults.maximumEdgeLength(), 0.1F, 128.0F),
                values.decimal("ground.maximum-edge-error", defaults.maximumEdgeError(), 0.01F, 16.0F),
                values.integer("ground.minimum-region-size", defaults.minimumRegionSize(), 0, 1_000_000),
                values.integer("ground.merged-region-size", defaults.mergedRegionSize(), 0, 1_000_000),
                values.integer("ground.maximum-vertices-per-polygon", defaults.maximumVerticesPerPolygon(), 3, 12),
                values.decimal("ground.detail-sample-distance", defaults.detailSampleDistance(), 0.0F, 64.0F),
                values.decimal("ground.detail-sample-maximum-error", defaults.detailSampleMaximumError(), 0.0F, 16.0F),
                values.integer("ground.span-merge-threshold", defaults.spanMergeThreshold(), 0, 256),
                values.longInteger("ground.maximum-triangles", defaults.maximumTriangles(), 10_000L, 16_000_000L),
                values.longInteger("ground.maximum-cell-count", defaults.maximumCellCount(), 100_000L, 64_000_000L),
                values.longInteger("ground.maximum-generated-links", defaults.maximumGeneratedLinks(), 0L, 1_000_000L));
    }

    private static MinecraftNavigationSettings.Query query(
            TypedProperties values, MinecraftNavigationSettings.Query defaults) {
        return new MinecraftNavigationSettings.Query(
                values.longInteger("query.maximum-path-polygons", defaults.maximumPathPolygons(), 64L, 1_000_000L),
                values.longInteger(
                        "query.maximum-straight-path-points", defaults.maximumStraightPathPoints(), 64L, 1_000_000L),
                values.decimal("query.preferred-wall-margin", defaults.preferredWallMargin(), 0.0F, 16.0F),
                values.decimal("query.clearance-weight", defaults.clearanceWeight(), 0.0F, 128.0F),
                values.integer("query.smoothing-iterations", defaults.smoothingIterations(), 0, 64),
                values.longInteger(
                        "query.maximum-expanded-nodes", defaults.maximumExpandedNodes(), 1L, 1_000_000_000L));
    }

    private static MinecraftNavigationSettings.Agent agent(
            TypedProperties values, MinecraftNavigationSettings.Agent defaults) {
        return new MinecraftNavigationSettings.Agent(
                values.decimal("agent.maximum-speed", defaults.maximumSpeed(), 0.0F, 128.0F),
                values.decimal("agent.maximum-acceleration", defaults.maximumAcceleration(), 0.0F, 512.0F),
                values.decimal("agent.maximum-deceleration", defaults.maximumDeceleration(), 0.0F, 512.0F),
                values.decimal("agent.maximum-jerk", defaults.maximumJerk(), 0.0F, 4_096.0F),
                values.decimal("agent.maximum-turn-rate-radians", defaults.maximumTurnRateRadians(), 0.0F, 64.0F),
                values.bool("agent.move-only-in-facing-direction", defaults.moveOnlyInFacingDirection()));
    }

    private static MinecraftNavigationSettings.Recovery recovery(
            TypedProperties values, MinecraftNavigationSettings.Recovery defaults) {
        return new MinecraftNavigationSettings.Recovery(
                values.integer("recovery.maximum-attempts", defaults.maximumAttempts(), 0, 32),
                values.decimal(
                        "recovery.native-operation-timeout-seconds",
                        defaults.nativeOperationTimeoutSeconds(),
                        1.0F,
                        300.0F));
    }

    private static void writeDefaults(Path path, MinecraftNavigationSettings settings) throws IOException {
        Path parent = path.toAbsolutePath().normalize().getParent();
        if (parent == null) {
            throw new IOException("configuration path has no parent: " + path);
        }
        Files.createDirectories(parent);
        Path temporary = Files.createTempFile(parent, path.getFileName().toString(), ".tmp");
        try {
            try (BufferedWriter writer = Files.newBufferedWriter(temporary, StandardCharsets.UTF_8)) {
                writer.write("# BeyondTheStars Minecraft navigation settings\n");
                writer.write("# Smaller cells improve block fidelity but increase build cost nonlinearly.\n");
                writer.write("# Changes apply after restarting the Minecraft client.\n");
                for (Map.Entry<String, String> entry : settings.properties().entrySet().stream()
                        .sorted(Map.Entry.comparingByKey())
                        .toList()) {
                    writer.write(entry.getKey());
                    writer.write('=');
                    writer.write(entry.getValue());
                    writer.newLine();
                }
            }
            try {
                Files.move(temporary, path, StandardCopyOption.ATOMIC_MOVE);
            } catch (AtomicMoveNotSupportedException ignored) {
                Files.move(temporary, path);
            }
        } finally {
            Files.deleteIfExists(temporary);
        }
    }

    public record LoadResult(Path path, MinecraftNavigationSettings settings, List<String> warnings) {
        public LoadResult {
            warnings = List.copyOf(warnings);
        }
    }
}

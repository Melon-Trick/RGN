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
        boolean migrated = migrateLegacyDefaults(source);
        TypedProperties values = new TypedProperties(source);
        values.integer(
                "schema-version",
                MinecraftNavigationSettings.SCHEMA_VERSION,
                MinecraftNavigationSettings.SCHEMA_VERSION,
                MinecraftNavigationSettings.SCHEMA_VERSION);
        MinecraftNavigationSettings defaults = MinecraftNavigationSettings.defaults();
        MinecraftNavigationSettings.Capture capture = capture(values, defaults.capture());
        MinecraftNavigationSettings.GroundMesh ground = ground(values, defaults.groundMesh());
        boolean groundBudgetRaised = ground.maximumTriangles() < capture.maximumTriangles();
        if (groundBudgetRaised) {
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
        MinecraftNavigationSettings.Query query = query(values, defaults.query());
        MinecraftNavigationSettings.Agent agent = agent(values, defaults.agent());
        MinecraftNavigationSettings.Following following = following(values, defaults.following());
        MinecraftNavigationSettings.Streaming streaming = streaming(values, defaults.streaming());
        MinecraftNavigationSettings.Recovery recovery = recovery(values, defaults.recovery());
        MinecraftNavigationSettings.Preview preview = new MinecraftNavigationSettings.Preview(
                values.decimal("preview.sample-distance", defaults.preview().sampleDistance(), 0.01F, 4.0F),
                values.integer("preview.maximum-points", defaults.preview().maximumPoints(), 2, 65_536));
        List<String> warnings = new ArrayList<>(values.warnings());
        if (groundBudgetRaised) {
            warnings.add(
                    "ground.maximum-triangles is below capture.maximum-triangles; using " + capture.maximumTriangles());
        }
        MinecraftNavigationSettings settings =
                new MinecraftNavigationSettings(capture, ground, query, agent, following, streaming, recovery, preview);
        if (migrated) {
            warnings.add("legacy navigation settings migrated to schema-version="
                    + MinecraftNavigationSettings.SCHEMA_VERSION
                    + " without reducing navigation budgets");
            writeDefaults(path, settings);
        }
        return new LoadResult(path.toAbsolutePath().normalize(), settings, warnings);
    }

    private static boolean migrateLegacyDefaults(Properties source) {
        String schema = source.getProperty("schema-version", "").trim();
        if (!"2".equals(schema) && !"3".equals(schema) && !"4".equals(schema) && !"5".equals(schema)) {
            return false;
        }
        MinecraftNavigationSettings defaults = MinecraftNavigationSettings.defaults();
        if ("3".equals(schema)) {
            replaceIfUnchanged(
                    source,
                    "capture.maximum-triangles",
                    "200000",
                    defaults.capture().maximumTriangles());
            replaceIfUnchanged(
                    source,
                    "capture.vertical-margin-blocks",
                    "24",
                    defaults.capture().verticalMarginBlocks());
            replaceIfUnchanged(
                    source, "ground.cell-size", "0.25", defaults.groundMesh().cellSize());
            replaceIfUnchanged(
                    source,
                    "ground.maximum-triangles",
                    "200000",
                    defaults.groundMesh().maximumTriangles());
            replaceIfUnchanged(
                    source,
                    "ground.maximum-cell-count",
                    "2000000",
                    defaults.groundMesh().maximumCellCount());
            replaceIfUnchanged(
                    source,
                    "ground.maximum-generated-links",
                    "2048",
                    defaults.groundMesh().maximumGeneratedLinks());
            replaceIfUnchanged(
                    source,
                    "query.maximum-path-polygons",
                    "4096",
                    defaults.query().maximumPathPolygons());
            replaceIfUnchanged(
                    source,
                    "query.maximum-straight-path-points",
                    "1024",
                    defaults.query().maximumStraightPathPoints());
            replaceIfUnchanged(
                    source,
                    "query.maximum-expanded-nodes",
                    "100000",
                    defaults.query().maximumExpandedNodes());
        }
        replaceIfUnchanged(
                source, "agent.maximum-speed", "4.0", defaults.agent().maximumSpeed());
        source.setProperty("schema-version", Integer.toString(MinecraftNavigationSettings.SCHEMA_VERSION));
        return true;
    }

    private static void replaceIfUnchanged(Properties source, String key, String formerDefault, Number replacement) {
        if (formerDefault.equals(source.getProperty(key, "").trim())) {
            source.setProperty(key, replacement.toString());
        }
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

    private static MinecraftNavigationSettings.Following following(
            TypedProperties values, MinecraftNavigationSettings.Following defaults) {
        float waypointTolerance =
                values.decimal("following.waypoint-tolerance", defaults.waypointTolerance(), 0.0F, 16.0F);
        return new MinecraftNavigationSettings.Following(
                waypointTolerance,
                values.decimal("following.look-ahead-distance", defaults.lookAheadDistance(), waypointTolerance, 64.0F),
                values.decimal("following.slowdown-distance", defaults.slowdownDistance(), 0.01F, 64.0F),
                values.decimal(
                        "following.keyboard-sector-hysteresis-degrees",
                        defaults.keyboardSectorHysteresisDegrees(),
                        0.0F,
                        20.0F));
    }

    private static MinecraftNavigationSettings.Streaming streaming(
            TypedProperties values, MinecraftNavigationSettings.Streaming defaults) {
        return new MinecraftNavigationSettings.Streaming(
                values.integer("streaming.maximum-cached-regions", defaults.maximumCachedRegions(), 1, 64));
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
                Files.move(temporary, path, StandardCopyOption.ATOMIC_MOVE, StandardCopyOption.REPLACE_EXISTING);
            } catch (AtomicMoveNotSupportedException ignored) {
                Files.move(temporary, path, StandardCopyOption.REPLACE_EXISTING);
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

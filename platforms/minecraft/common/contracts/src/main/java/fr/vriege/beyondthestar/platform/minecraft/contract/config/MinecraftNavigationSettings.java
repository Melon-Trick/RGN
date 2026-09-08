package fr.vriege.beyondthestar.platform.minecraft.contract.config;

import java.util.LinkedHashMap;
import java.util.Map;

/**
 * Complete, validated Minecraft navigation policy.
 *
 * <p>Physical values derived from the live player stay outside this policy. Everything that is a
 * quality, memory, latency or recovery choice lives here so the Fabric adapter, diagnostics and
 * offline replay runner all consume the same immutable snapshot.</p>
 */
public record MinecraftNavigationSettings(
        Capture capture,
        GroundMesh groundMesh,
        Query query,
        Agent agent,
        Following following,
        Streaming streaming,
        Recovery recovery,
        Preview preview) {
    public static final int SCHEMA_VERSION = 7;

    public MinecraftNavigationSettings {
        if (capture == null
                || groundMesh == null
                || query == null
                || agent == null
                || following == null
                || streaming == null
                || recovery == null
                || preview == null) {
            throw new NullPointerException("Minecraft navigation setting groups must not be null");
        }
        if (groundMesh.maximumTriangles() < capture.maximumTriangles()) {
            throw new IllegalArgumentException("ground.maximum-triangles must be at least capture.maximum-triangles");
        }
    }

    public static MinecraftNavigationSettings defaults() {
        return new MinecraftNavigationSettings(
                Capture.defaults(),
                GroundMesh.defaults(),
                Query.defaults(),
                Agent.defaults(),
                Following.defaults(),
                Streaming.defaults(),
                Recovery.defaults(),
                Preview.defaults());
    }

    /** Stable names used by configuration files and failure-report environments. */
    public Map<String, String> properties() {
        Map<String, String> values = new LinkedHashMap<>();
        values.put("schema-version", Integer.toString(SCHEMA_VERSION));
        capture.appendTo(values);
        groundMesh.appendTo(values);
        query.appendTo(values);
        agent.appendTo(values);
        following.appendTo(values);
        streaming.appendTo(values);
        recovery.appendTo(values);
        preview.appendTo(values);
        return Map.copyOf(values);
    }

    /** Render-only arc-length sampling, independently bounded from search and motion quality. */
    public record Preview(float sampleDistance, int maximumPoints) {
        public Preview {
            requireRange(sampleDistance, 0.01F, 4.0F, "preview.sample-distance");
            requireRange(maximumPoints, 2, 65_536, "preview.maximum-points");
        }

        public static Preview defaults() {
            return new Preview(0.25F, 8_192);
        }

        private void appendTo(Map<String, String> values) {
            values.put("preview.sample-distance", Float.toString(sampleDistance));
            values.put("preview.maximum-points", Integer.toString(maximumPoints));
        }
    }

    public record Capture(
            int blocksPerTick,
            int maximumRouteChunks,
            int maximumTriangles,
            int corridorPaddingChunks,
            int verticalMarginBlocks) {
        public Capture {
            requireRange(blocksPerTick, 1_000, 1_000_000, "capture.blocks-per-tick");
            requireRange(maximumRouteChunks, 1, 64, "capture.maximum-route-chunks");
            requireRange(maximumTriangles, 10_000, 4_000_000, "capture.maximum-triangles");
            requireRange(corridorPaddingChunks, 0, 8, "capture.corridor-padding-chunks");
            requireRange(verticalMarginBlocks, 4, 384, "capture.vertical-margin-blocks");
        }

        public static Capture defaults() {
            return new Capture(30_000, 4, 250_000, 1, 32);
        }

        private void appendTo(Map<String, String> values) {
            values.put("capture.blocks-per-tick", Integer.toString(blocksPerTick));
            values.put("capture.maximum-route-chunks", Integer.toString(maximumRouteChunks));
            values.put("capture.maximum-triangles", Integer.toString(maximumTriangles));
            values.put("capture.corridor-padding-chunks", Integer.toString(corridorPaddingChunks));
            values.put("capture.vertical-margin-blocks", Integer.toString(verticalMarginBlocks));
        }
    }

    public record GroundMesh(
            float cellSize,
            float cellHeight,
            float maximumWalkableSlopeDegrees,
            float maximumEdgeLength,
            float maximumEdgeError,
            int minimumRegionSize,
            int mergedRegionSize,
            int maximumVerticesPerPolygon,
            float detailSampleDistance,
            float detailSampleMaximumError,
            int spanMergeThreshold,
            long maximumTriangles,
            long maximumCellCount,
            long maximumGeneratedLinks) {
        public GroundMesh {
            requireRange(cellSize, 0.05F, 1.0F, "ground.cell-size");
            requireRange(cellHeight, 0.025F, 1.0F, "ground.cell-height");
            requireRange(maximumWalkableSlopeDegrees, 0.0F, 90.0F, "ground.maximum-walkable-slope-degrees");
            requireRange(maximumEdgeLength, 0.1F, 128.0F, "ground.maximum-edge-length");
            requireRange(maximumEdgeError, 0.01F, 16.0F, "ground.maximum-edge-error");
            requireRange(minimumRegionSize, 0, 1_000_000, "ground.minimum-region-size");
            requireRange(mergedRegionSize, 0, 1_000_000, "ground.merged-region-size");
            requireRange(maximumVerticesPerPolygon, 3, 12, "ground.maximum-vertices-per-polygon");
            requireRange(detailSampleDistance, 0.0F, 64.0F, "ground.detail-sample-distance");
            requireRange(detailSampleMaximumError, 0.0F, 16.0F, "ground.detail-sample-maximum-error");
            requireRange(spanMergeThreshold, 0, 256, "ground.span-merge-threshold");
            requireRange(maximumTriangles, 10_000L, 16_000_000L, "ground.maximum-triangles");
            requireRange(maximumCellCount, 100_000L, 64_000_000L, "ground.maximum-cell-count");
            requireRange(maximumGeneratedLinks, 0L, 1_000_000L, "ground.maximum-generated-links");
        }

        public static GroundMesh defaults() {
            return new GroundMesh(
                    0.10F, 0.10F, 50.0F, 12.0F, 1.3F, 1, 4, 6, 6.0F, 1.0F, 1, 4_000_000L, 12_000_000L, 8_192L);
        }

        private void appendTo(Map<String, String> values) {
            values.put("ground.cell-size", Float.toString(cellSize));
            values.put("ground.cell-height", Float.toString(cellHeight));
            values.put("ground.maximum-walkable-slope-degrees", Float.toString(maximumWalkableSlopeDegrees));
            values.put("ground.maximum-edge-length", Float.toString(maximumEdgeLength));
            values.put("ground.maximum-edge-error", Float.toString(maximumEdgeError));
            values.put("ground.minimum-region-size", Integer.toString(minimumRegionSize));
            values.put("ground.merged-region-size", Integer.toString(mergedRegionSize));
            values.put("ground.maximum-vertices-per-polygon", Integer.toString(maximumVerticesPerPolygon));
            values.put("ground.detail-sample-distance", Float.toString(detailSampleDistance));
            values.put("ground.detail-sample-maximum-error", Float.toString(detailSampleMaximumError));
            values.put("ground.span-merge-threshold", Integer.toString(spanMergeThreshold));
            values.put("ground.maximum-triangles", Long.toString(maximumTriangles));
            values.put("ground.maximum-cell-count", Long.toString(maximumCellCount));
            values.put("ground.maximum-generated-links", Long.toString(maximumGeneratedLinks));
        }
    }

    public record Query(
            long maximumPathPolygons,
            long maximumStraightPathPoints,
            float preferredWallMargin,
            float clearanceWeight,
            int smoothingIterations,
            long maximumExpandedNodes) {
        public Query(
                long maximumPathPolygons,
                long maximumStraightPathPoints,
                float preferredWallMargin,
                float clearanceWeight,
                int smoothingIterations) {
            this(
                    maximumPathPolygons,
                    maximumStraightPathPoints,
                    preferredWallMargin,
                    clearanceWeight,
                    smoothingIterations,
                    250_000L);
        }

        public Query {
            requireRange(maximumPathPolygons, 64L, 1_000_000L, "query.maximum-path-polygons");
            requireRange(maximumStraightPathPoints, 64L, 1_000_000L, "query.maximum-straight-path-points");
            requireRange(preferredWallMargin, 0.0F, 16.0F, "query.preferred-wall-margin");
            requireRange(clearanceWeight, 0.0F, 128.0F, "query.clearance-weight");
            requireRange(smoothingIterations, 0, 64, "query.smoothing-iterations");
            requireRange(maximumExpandedNodes, 1L, 1_000_000_000L, "query.maximum-expanded-nodes");
        }

        public static Query defaults() {
            return new Query(8_192L, 2_048L, 0.45F, 2.0F, 4, 250_000L);
        }

        private void appendTo(Map<String, String> values) {
            values.put("query.maximum-path-polygons", Long.toString(maximumPathPolygons));
            values.put("query.maximum-straight-path-points", Long.toString(maximumStraightPathPoints));
            values.put("query.preferred-wall-margin", Float.toString(preferredWallMargin));
            values.put("query.clearance-weight", Float.toString(clearanceWeight));
            values.put("query.smoothing-iterations", Integer.toString(smoothingIterations));
            values.put("query.maximum-expanded-nodes", Long.toString(maximumExpandedNodes));
        }
    }

    public record Agent(
            float maximumSpeed,
            float maximumAcceleration,
            float maximumDeceleration,
            float maximumJerk,
            float maximumTurnRateRadians,
            boolean moveOnlyInFacingDirection) {
        public Agent {
            requireRange(maximumSpeed, 0.0F, 128.0F, "agent.maximum-speed");
            requireRange(maximumAcceleration, 0.0F, 512.0F, "agent.maximum-acceleration");
            requireRange(maximumDeceleration, 0.0F, 512.0F, "agent.maximum-deceleration");
            requireRange(maximumJerk, 0.0F, 4_096.0F, "agent.maximum-jerk");
            requireRange(maximumTurnRateRadians, 0.0F, 64.0F, "agent.maximum-turn-rate-radians");
        }

        public static Agent defaults() {
            return new Agent(5.612F, 12.0F, 16.0F, 96.0F, (float) (Math.PI * 2.0), false);
        }

        private void appendTo(Map<String, String> values) {
            values.put("agent.maximum-speed", Float.toString(maximumSpeed));
            values.put("agent.maximum-acceleration", Float.toString(maximumAcceleration));
            values.put("agent.maximum-deceleration", Float.toString(maximumDeceleration));
            values.put("agent.maximum-jerk", Float.toString(maximumJerk));
            values.put("agent.maximum-turn-rate-radians", Float.toString(maximumTurnRateRadians));
            values.put("agent.move-only-in-facing-direction", Boolean.toString(moveOnlyInFacingDirection));
        }
    }

    public record Following(
            float waypointTolerance,
            float lookAheadDistance,
            float slowdownDistance,
            float keyboardSectorHysteresisDegrees) {
        public Following(float waypointTolerance, float lookAheadDistance, float slowdownDistance) {
            this(waypointTolerance, lookAheadDistance, slowdownDistance, 6.0F);
        }

        public Following {
            requireRange(waypointTolerance, 0.0F, 16.0F, "following.waypoint-tolerance");
            requireRange(lookAheadDistance, waypointTolerance, 64.0F, "following.look-ahead-distance");
            requireRange(slowdownDistance, 0.01F, 64.0F, "following.slowdown-distance");
            requireRange(keyboardSectorHysteresisDegrees, 0.0F, 20.0F, "following.keyboard-sector-hysteresis-degrees");
        }

        public static Following defaults() {
            return new Following(0.3F, 2.5F, 1.5F, 6.0F);
        }

        private void appendTo(Map<String, String> values) {
            values.put("following.waypoint-tolerance", Float.toString(waypointTolerance));
            values.put("following.look-ahead-distance", Float.toString(lookAheadDistance));
            values.put("following.slowdown-distance", Float.toString(slowdownDistance));
            values.put("following.keyboard-sector-hysteresis-degrees", Float.toString(keyboardSectorHysteresisDegrees));
        }
    }

    public record Streaming(int maximumCachedRegions) {
        public Streaming {
            requireRange(maximumCachedRegions, 1, 64, "streaming.maximum-cached-regions");
        }

        public static Streaming defaults() {
            return new Streaming(8);
        }

        private void appendTo(Map<String, String> values) {
            values.put("streaming.maximum-cached-regions", Integer.toString(maximumCachedRegions));
        }
    }

    public record Recovery(int maximumAttempts, float nativeOperationTimeoutSeconds) {
        public Recovery {
            requireRange(maximumAttempts, 0, 32, "recovery.maximum-attempts");
            requireRange(nativeOperationTimeoutSeconds, 1.0F, 300.0F, "recovery.native-operation-timeout-seconds");
        }

        public static Recovery defaults() {
            return new Recovery(3, 30.0F);
        }

        private void appendTo(Map<String, String> values) {
            values.put("recovery.maximum-attempts", Integer.toString(maximumAttempts));
            values.put("recovery.native-operation-timeout-seconds", Float.toString(nativeOperationTimeoutSeconds));
        }
    }

    private static void requireRange(int value, int minimum, int maximum, String name) {
        if (value < minimum || value > maximum) {
            throw new IllegalArgumentException(name + " must be in [" + minimum + ", " + maximum + "]");
        }
    }

    private static void requireRange(long value, long minimum, long maximum, String name) {
        if (value < minimum || value > maximum) {
            throw new IllegalArgumentException(name + " must be in [" + minimum + ", " + maximum + "]");
        }
    }

    private static void requireRange(float value, float minimum, float maximum, String name) {
        if (!Float.isFinite(value) || value < minimum || value > maximum) {
            throw new IllegalArgumentException(name + " must be finite and in [" + minimum + ", " + maximum + "]");
        }
    }
}

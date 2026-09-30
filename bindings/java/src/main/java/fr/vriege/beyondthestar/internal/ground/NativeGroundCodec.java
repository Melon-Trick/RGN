package fr.vriege.beyondthestar.internal.ground;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.navigation.engine.GroundLodPolicy;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingState;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingUpdate;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.lang.foreign.MemorySegment;

/** Internal ABI codec owned by ground. */
public final class NativeGroundCodec {
    static {
        NativeStructures.requireSupportedRuntime();
    }

    private NativeGroundCodec() {}

    public static void writeGroundConfig(MemorySegment target, GroundNavigationConfig config) {
        target.set(JAVA_LONG, NativeAbi.GroundSettings.MAXIMUM_INSPECTION_CELLS, config.maximumInspectionCells());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.CELL_SIZE, config.cellSize());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.CELL_HEIGHT, config.cellHeight());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.MAXIMUM_WALKABLE_SLOPE, config.maximumWalkableSlopeDegrees());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.AGENT_HEIGHT, config.agentHeight());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.AGENT_RADIUS, config.agentRadius());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.MAXIMUM_CLIMB, config.maximumClimb());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.MAXIMUM_EDGE_LENGTH, config.maximumEdgeLength());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.MAXIMUM_EDGE_ERROR, config.maximumEdgeError());
        target.set(JAVA_INT, NativeAbi.GroundSettings.MINIMUM_REGION_SIZE, config.minimumRegionSize());
        target.set(JAVA_INT, NativeAbi.GroundSettings.MERGED_REGION_SIZE, config.mergedRegionSize());
        target.set(JAVA_INT, NativeAbi.GroundSettings.MAXIMUM_VERTICES_PER_POLYGON, config.maximumVerticesPerPolygon());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.DETAIL_SAMPLE_DISTANCE, config.detailSampleDistance());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.DETAIL_SAMPLE_MAXIMUM_ERROR, config.detailSampleMaximumError());
        target.set(JAVA_INT, NativeAbi.GroundSettings.SPAN_MERGE_THRESHOLD, config.spanMergeThreshold());
        target.set(JAVA_LONG, NativeAbi.GroundSettings.MAXIMUM_TRIANGLES, config.maximumTriangles());
        target.set(JAVA_LONG, NativeAbi.GroundSettings.MAXIMUM_CELL_COUNT, config.maximumCellCount());
        target.set(JAVA_LONG, NativeAbi.GroundSettings.MAXIMUM_PATH_POLYGONS, config.maximumPathPolygons());
        target.set(
                JAVA_LONG, NativeAbi.GroundSettings.MAXIMUM_STRAIGHT_PATH_POINTS, config.maximumStraightPathPoints());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.MAXIMUM_JUMP_RISE, config.maximumJumpRise());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.MAXIMUM_JUMP_DISTANCE, config.maximumJumpDistance());
        target.set(JAVA_LONG, NativeAbi.GroundSettings.MAXIMUM_GENERATED_LINKS, config.maximumGeneratedLinks());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.MAXIMUM_FALL_DISTANCE, config.maximumFallDistance());
        target.set(JAVA_LONG, NativeAbi.GroundSettings.CANDIDATE_LINK_OVERSAMPLING, config.candidateLinkOversampling());
        target.set(JAVA_LONG, NativeAbi.GroundSettings.MAXIMUM_CANDIDATE_LINKS, config.maximumCandidateLinks());
        target.set(
                JAVA_LONG,
                NativeAbi.GroundSettings.MAXIMUM_REJECTED_LINK_DIAGNOSTICS,
                config.maximumRejectedLinkDiagnostics());
        target.set(
                JAVA_INT,
                NativeAbi.GroundSettings.REGION_PARTITIONING,
                config.regionPartitioning().nativeValue());
    }

    public static void writeGroundStreamingConfig(MemorySegment target, GroundStreamingConfig config) {
        writeGroundStreamingConfig(target, config, GroundLodPolicy.defaults());
    }

    public static void writeGroundStreamingConfig(
            MemorySegment target, GroundStreamingConfig config, GroundLodPolicy policy) {
        target.set(JAVA_FLOAT, NativeAbi.GroundStreamingSettings.TILE_SIZE, config.tileSize());
        target.set(JAVA_FLOAT, NativeAbi.GroundStreamingSettings.TILE_BORDER, config.tileBorder());
        target.set(JAVA_FLOAT, NativeAbi.GroundStreamingSettings.COARSE_CELL_SCALE, config.coarseCellScale());
        target.set(JAVA_LONG, NativeAbi.GroundStreamingSettings.MAXIMUM_TILES, config.maximumTiles());
        target.set(
                JAVA_LONG, NativeAbi.GroundStreamingSettings.MAXIMUM_INPUT_TRIANGLES, config.maximumInputTriangles());
        target.set(
                JAVA_LONG,
                NativeAbi.GroundStreamingSettings.MAXIMUM_TRIANGLE_REFERENCES,
                config.maximumTriangleReferences());
        target.set(
                JAVA_INT,
                NativeAbi.GroundStreamingSettings.ASYNCHRONOUS_REFINEMENT,
                config.asynchronousRefinement() ? 1 : 0);
        target.set(JAVA_FLOAT, NativeAbi.GroundStreamingSettings.MINIMUM_AGENT_RADIUS, policy.minimumAgentRadius());
        target.set(JAVA_FLOAT, NativeAbi.GroundStreamingSettings.MAXIMUM_AGENT_RADIUS, policy.maximumAgentRadius());
        target.set(JAVA_FLOAT, NativeAbi.GroundStreamingSettings.TRAVERSAL_COST_SCALE, policy.traversalCostScale());
        target.set(JAVA_INT, NativeAbi.GroundStreamingSettings.DETAIL_LEVEL, policy.detailLevel());
        target.set(JAVA_LONG, NativeAbi.GroundStreamingSettings.MAXIMUM_CACHED_PATHS, policy.maximumCachedPaths());
    }

    public static GroundStreamingState readGroundStreamingState(MemorySegment source) {
        return new GroundStreamingState(
                source.get(JAVA_LONG, NativeAbi.GroundStreamingState.REVISION),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingState.ACTIVE_TILE_COUNT),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingState.COARSE_TILE_COUNT),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingState.PENDING_REFINEMENT_COUNT),
                NativeStatus.fromNative(source.get(JAVA_INT, NativeAbi.GroundStreamingState.REFINEMENT_STATUS)));
    }

    public static GroundStreamingUpdate readGroundStreamingUpdate(MemorySegment source) {
        return new GroundStreamingUpdate(
                source.get(JAVA_LONG, NativeAbi.GroundStreamingUpdate.REVISION),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingUpdate.INPUT_TRIANGLE_COUNT),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingUpdate.ACTIVE_TILE_COUNT),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingUpdate.UNCHANGED_TILE_COUNT),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingUpdate.REBUILT_TILE_COUNT),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingUpdate.REMOVED_TILE_COUNT),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingUpdate.PENDING_REFINEMENT_COUNT),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingUpdate.PARTITION_NANOSECONDS),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingUpdate.COARSE_BUILD_NANOSECONDS),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingUpdate.PUBLICATION_NANOSECONDS),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingUpdate.TOTAL_NANOSECONDS));
    }
}

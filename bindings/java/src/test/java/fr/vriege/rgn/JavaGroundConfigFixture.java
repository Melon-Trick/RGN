package fr.vriege.rgn;

import fr.vriege.rgn.navigation.ground.GroundNavigationConfig;
import fr.vriege.rgn.navigation.ground.GroundRegionPartitioning;

/** Shared immutable-policy fixture; compatibility defaults remain owned by the public constructors. */
final class JavaGroundConfigFixture {
    private JavaGroundConfigFixture() {}

    enum Constructor {
        COMPLETE,
        NO_INSPECTION,
        LEGACY
    }

    static GroundNavigationConfig configuration(
            GroundNavigationConfig base, float scale, float edge, float error, Constructor constructor) {
        return configuration(
                base,
                scale,
                edge,
                error,
                base.maximumWalkableSlopeDegrees(),
                base.maximumVerticesPerPolygon(),
                base.maximumStraightPathPoints(),
                constructor);
    }

    static GroundNavigationConfig configuration(
            GroundNavigationConfig base,
            float scale,
            float edge,
            float error,
            float slope,
            int vertices,
            long points,
            Constructor constructor) {
        return switch (constructor) {
            case COMPLETE ->
                new GroundNavigationConfig(
                        base.cellSize() * scale,
                        base.cellHeight() * scale,
                        slope,
                        base.agentHeight() * scale,
                        base.agentRadius() * scale,
                        base.maximumClimb() * scale,
                        base.maximumJumpRise() * scale,
                        base.maximumJumpDistance() * scale,
                        base.maximumFallDistance() * scale,
                        edge,
                        error,
                        base.minimumRegionSize(),
                        base.mergedRegionSize(),
                        vertices,
                        base.detailSampleDistance(),
                        base.detailSampleMaximumError(),
                        base.spanMergeThreshold(),
                        base.maximumTriangles(),
                        base.maximumCellCount(),
                        base.maximumPathPolygons(),
                        points,
                        0,
                        base.candidateLinkOversampling(),
                        base.maximumCandidateLinks(),
                        base.maximumRejectedLinkDiagnostics(),
                        base.regionPartitioning(),
                        base.maximumInspectionCells());
            case NO_INSPECTION ->
                new GroundNavigationConfig(
                        base.cellSize() * scale,
                        base.cellHeight() * scale,
                        slope,
                        base.agentHeight() * scale,
                        base.agentRadius() * scale,
                        base.maximumClimb() * scale,
                        base.maximumJumpRise() * scale,
                        base.maximumJumpDistance() * scale,
                        base.maximumFallDistance() * scale,
                        edge,
                        error,
                        base.minimumRegionSize(),
                        base.mergedRegionSize(),
                        vertices,
                        base.detailSampleDistance(),
                        base.detailSampleMaximumError(),
                        base.spanMergeThreshold(),
                        base.maximumTriangles(),
                        base.maximumCellCount(),
                        base.maximumPathPolygons(),
                        points,
                        0,
                        base.candidateLinkOversampling(),
                        base.maximumCandidateLinks(),
                        base.maximumRejectedLinkDiagnostics(),
                        base.regionPartitioning());
            case LEGACY ->
                new GroundNavigationConfig(
                        base.cellSize() * scale,
                        base.cellHeight() * scale,
                        slope,
                        base.agentHeight() * scale,
                        base.agentRadius() * scale,
                        base.maximumClimb() * scale,
                        base.maximumJumpRise() * scale,
                        base.maximumJumpDistance() * scale,
                        base.maximumFallDistance() * scale,
                        edge,
                        error,
                        base.minimumRegionSize(),
                        base.mergedRegionSize(),
                        vertices,
                        base.detailSampleDistance(),
                        base.detailSampleMaximumError(),
                        base.spanMergeThreshold(),
                        base.maximumTriangles(),
                        base.maximumCellCount(),
                        base.maximumPathPolygons(),
                        points,
                        0);
        };
    }

    static GroundNavigationConfig rasterPolicy(float scale, GroundRegionPartitioning partition) {
        var base = GroundNavigationConfig.defaults();
        return new GroundNavigationConfig(
                scale,
                scale,
                base.maximumWalkableSlopeDegrees(),
                scale,
                0,
                0,
                0,
                base.maximumJumpDistance(),
                base.maximumFallDistance(),
                base.maximumEdgeLength() * scale,
                base.maximumEdgeError(),
                0,
                0,
                base.maximumVerticesPerPolygon(),
                0,
                base.detailSampleMaximumError(),
                base.spanMergeThreshold(),
                base.maximumTriangles(),
                base.maximumCellCount(),
                base.maximumPathPolygons(),
                base.maximumStraightPathPoints(),
                0,
                base.candidateLinkOversampling(),
                base.maximumCandidateLinks(),
                base.maximumRejectedLinkDiagnostics(),
                partition,
                0);
    }
}

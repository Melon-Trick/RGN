package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundRegionPartitioning;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingConfig;
import java.util.Objects;

/** Callback-local configuration. The owning API validates and publishes after the callback returns. */
public final class NavigationGroundSetup {
    private float cellSize;
    private float cellHeight;
    private float maximumWalkableSlopeDegrees;
    private float agentHeight;
    private float agentRadius;
    private float maximumClimb;
    private float maximumJumpRise;
    private float maximumJumpDistance;
    private float maximumFallDistance;
    private float maximumEdgeLength;
    private float maximumEdgeError;
    private int minimumRegionSize;
    private int mergedRegionSize;
    private int maximumVerticesPerPolygon;
    private float detailSampleDistance;
    private float detailSampleMaximumError;
    private int spanMergeThreshold;
    private long maximumTriangles;
    private long maximumCellCount;
    private long maximumPathPolygons;
    private long maximumStraightPathPoints;
    private long maximumGeneratedLinks;
    private long candidateLinkOversampling;
    private long maximumCandidateLinks;
    private long maximumRejectedLinkDiagnostics;
    private GroundRegionPartitioning regionPartitioning;
    private long maximumInspectionCells;
    private GroundStreamingConfig streaming = GroundStreamingConfig.defaults();

    NavigationGroundSetup() {
        settings(GroundNavigationConfig.defaults());
    }

    /** Starts from a complete existing policy; subsequent setters override only selected fields.
     * @param value existing validated policy
     * @return this configuration
     */
    public NavigationGroundSetup settings(GroundNavigationConfig value) {
        Objects.requireNonNull(value, "value");
        cellSize = value.cellSize();
        cellHeight = value.cellHeight();
        maximumWalkableSlopeDegrees = value.maximumWalkableSlopeDegrees();
        agentHeight = value.agentHeight();
        agentRadius = value.agentRadius();
        maximumClimb = value.maximumClimb();
        maximumJumpRise = value.maximumJumpRise();
        maximumJumpDistance = value.maximumJumpDistance();
        maximumFallDistance = value.maximumFallDistance();
        maximumEdgeLength = value.maximumEdgeLength();
        maximumEdgeError = value.maximumEdgeError();
        minimumRegionSize = value.minimumRegionSize();
        mergedRegionSize = value.mergedRegionSize();
        maximumVerticesPerPolygon = value.maximumVerticesPerPolygon();
        detailSampleDistance = value.detailSampleDistance();
        detailSampleMaximumError = value.detailSampleMaximumError();
        spanMergeThreshold = value.spanMergeThreshold();
        maximumTriangles = value.maximumTriangles();
        maximumCellCount = value.maximumCellCount();
        maximumPathPolygons = value.maximumPathPolygons();
        maximumStraightPathPoints = value.maximumStraightPathPoints();
        maximumGeneratedLinks = value.maximumGeneratedLinks();
        candidateLinkOversampling = value.candidateLinkOversampling();
        maximumCandidateLinks = value.maximumCandidateLinks();
        maximumRejectedLinkDiagnostics = value.maximumRejectedLinkDiagnostics();
        regionPartitioning = value.regionPartitioning();
        maximumInspectionCells = value.maximumInspectionCells();
        return this;
    }

    /** Sets cellSize; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup cellSize(float value) {
        cellSize = value;
        return this;
    }

    /** Sets cellHeight; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup cellHeight(float value) {
        cellHeight = value;
        return this;
    }

    /** Sets maximumWalkableSlopeDegrees; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup maximumWalkableSlopeDegrees(float value) {
        maximumWalkableSlopeDegrees = value;
        return this;
    }

    /** Sets agentHeight; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup agentHeight(float value) {
        agentHeight = value;
        return this;
    }

    /** Sets agentRadius; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup agentRadius(float value) {
        agentRadius = value;
        return this;
    }

    /** Sets maximumClimb; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup maximumClimb(float value) {
        maximumClimb = value;
        return this;
    }

    /** Sets maximumJumpRise; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup maximumJumpRise(float value) {
        maximumJumpRise = value;
        return this;
    }

    /** Sets maximumJumpDistance; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup maximumJumpDistance(float value) {
        maximumJumpDistance = value;
        return this;
    }

    /** Sets maximumFallDistance; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup maximumFallDistance(float value) {
        maximumFallDistance = value;
        return this;
    }

    /** Sets maximumEdgeLength; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup maximumEdgeLength(float value) {
        maximumEdgeLength = value;
        return this;
    }

    /** Sets maximumEdgeError; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup maximumEdgeError(float value) {
        maximumEdgeError = value;
        return this;
    }

    /** Sets minimumRegionSize; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup minimumRegionSize(int value) {
        minimumRegionSize = value;
        return this;
    }

    /** Sets mergedRegionSize; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup mergedRegionSize(int value) {
        mergedRegionSize = value;
        return this;
    }

    /** Sets maximumVerticesPerPolygon; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup maximumVerticesPerPolygon(int value) {
        maximumVerticesPerPolygon = value;
        return this;
    }

    /** Sets detailSampleDistance; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup detailSampleDistance(float value) {
        detailSampleDistance = value;
        return this;
    }

    /** Sets detailSampleMaximumError; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup detailSampleMaximumError(float value) {
        detailSampleMaximumError = value;
        return this;
    }

    /** Sets spanMergeThreshold; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup spanMergeThreshold(int value) {
        spanMergeThreshold = value;
        return this;
    }

    /** Sets maximumTriangles; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup maximumTriangles(long value) {
        maximumTriangles = value;
        return this;
    }

    /** Sets maximumCellCount; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup maximumCellCount(long value) {
        maximumCellCount = value;
        return this;
    }

    /** Sets maximumPathPolygons; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup maximumPathPolygons(long value) {
        maximumPathPolygons = value;
        return this;
    }

    /** Sets maximumStraightPathPoints; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup maximumStraightPathPoints(long value) {
        maximumStraightPathPoints = value;
        return this;
    }

    /** Sets maximumGeneratedLinks; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup maximumGeneratedLinks(long value) {
        maximumGeneratedLinks = value;
        return this;
    }

    /** Sets candidateLinkOversampling; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup candidateLinkOversampling(long value) {
        candidateLinkOversampling = value;
        return this;
    }

    /** Sets maximumCandidateLinks; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup maximumCandidateLinks(long value) {
        maximumCandidateLinks = value;
        return this;
    }

    /** Sets maximumRejectedLinkDiagnostics; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup maximumRejectedLinkDiagnostics(long value) {
        maximumRejectedLinkDiagnostics = value;
        return this;
    }

    /** Sets regionPartitioning; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationGroundSetup regionPartitioning(GroundRegionPartitioning value) {
        regionPartitioning = Objects.requireNonNull(value, "value");
        return this;
    }

    /** Sets the streaming policy.
     * @param value complete policy
     * @return this configuration
     */
    public NavigationGroundSetup streaming(GroundStreamingConfig value) {
        streaming = Objects.requireNonNull(value, "value");
        return this;
    }

    GroundStreamingConfig streaming() {
        return streaming;
    }

    /**
     * Configures retained raster spans for inspection.
     * @param value maximum spans; zero disables capture
     * @return this configuration
     */
    public NavigationGroundSetup maximumInspectionCells(long value) {
        maximumInspectionCells = value;
        return this;
    }

    GroundNavigationConfig snapshot() {
        return new GroundNavigationConfig(
                cellSize,
                cellHeight,
                maximumWalkableSlopeDegrees,
                agentHeight,
                agentRadius,
                maximumClimb,
                maximumJumpRise,
                maximumJumpDistance,
                maximumFallDistance,
                maximumEdgeLength,
                maximumEdgeError,
                minimumRegionSize,
                mergedRegionSize,
                maximumVerticesPerPolygon,
                detailSampleDistance,
                detailSampleMaximumError,
                spanMergeThreshold,
                maximumTriangles,
                maximumCellCount,
                maximumPathPolygons,
                maximumStraightPathPoints,
                maximumGeneratedLinks,
                candidateLinkOversampling,
                maximumCandidateLinks,
                maximumRejectedLinkDiagnostics,
                regionPartitioning,
                maximumInspectionCells);
    }
}

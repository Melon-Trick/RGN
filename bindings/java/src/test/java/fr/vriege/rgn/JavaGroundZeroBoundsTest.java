package fr.vriege.rgn;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.TriangleMesh;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.ground.NativeGroundCodec;
import fr.vriege.rgn.navigation.NavigationDomains;
import fr.vriege.rgn.navigation.ground.GroundNavigationConfig;
import fr.vriege.rgn.navigation.ground.GroundRegionPartitioning;
import fr.vriege.rgn.navigation.query.PathQuery;
import java.lang.foreign.Arena;

/** Nonnegative polygonization settings must reach the existing native owners unchanged. */
final class JavaGroundZeroBoundsTest {
    private JavaGroundZeroBoundsTest() {}

    private enum Constructor {
        COMPLETE,
        NO_INSPECTION,
        LEGACY
    }

    static void runContracts() {
        var base = GroundNavigationConfig.defaults();
        int checked = 0, failed = 0;
        for (var constructor : Constructor.values()) {
            for (boolean edgeField : new boolean[] {true, false}) {
                for (float value : new float[] {0.F, -0.F, Float.MIN_VALUE, 1.F}) {
                    ++checked;
                    try {
                        var config = configuration(
                                base,
                                1,
                                edgeField ? value : base.maximumEdgeLength(),
                                edgeField ? base.maximumEdgeError() : value,
                                constructor);
                        float actual = edgeField ? config.maximumEdgeLength() : config.maximumEdgeError();
                        require(
                                Float.floatToRawIntBits(actual) == Float.floatToRawIntBits(value),
                                "accepted value replaced or normalized");
                        require(
                                config.maximumGeneratedLinks() == 0 && config.cellSize() == base.cellSize(),
                                "unrelated explicit settings changed");
                    } catch (RuntimeException | AssertionError failure) {
                        ++failed;
                        System.err.println(
                                "nonnegative polygonization refused: " + constructor + "/" + edgeField + "/" + value);
                    }
                }
                for (float invalid :
                        new float[] {-Float.MIN_VALUE, -1.F, Float.NEGATIVE_INFINITY, Float.POSITIVE_INFINITY, Float.NaN
                        }) {
                    ++checked;
                    try {
                        configuration(
                                base,
                                1,
                                edgeField ? invalid : base.maximumEdgeLength(),
                                edgeField ? base.maximumEdgeError() : invalid,
                                constructor);
                        ++failed;
                        System.err.println(
                                "invalid polygonization accepted: " + constructor + "/" + edgeField + "/" + invalid);
                    } catch (IllegalArgumentException expected) {
                        // The value owner rejects malformed scalars before any native call.
                    }
                }
            }
        }
        for (float value : new float[] {0.F, -0.F, Float.MIN_VALUE, 1.F}) {
            ++checked;
            try (var arena = Arena.ofConfined()) {
                var config = configuration(base, 1, value, value, Constructor.COMPLETE);
                var bytes = arena.allocate(NativeAbi.Size.GROUND_SETTINGS, JAVA_LONG.byteAlignment());
                NativeGroundCodec.writeGroundConfig(bytes, config);
                for (long offset : new long[] {
                    NativeAbi.GroundSettings.MAXIMUM_EDGE_LENGTH, NativeAbi.GroundSettings.MAXIMUM_EDGE_ERROR
                }) {
                    require(
                            Float.floatToRawIntBits(bytes.get(JAVA_FLOAT, offset)) == Float.floatToRawIntBits(value),
                            "C ABI transport replaced or normalized the explicit setting");
                }
            } catch (RuntimeException | AssertionError failure) {
                ++failed;
                System.err.println("polygonization transport failed: " + value);
            }
        }
        System.out.println(
                "Ground polygonization bounds: " + checked + " constructor/transport cases, " + failed + " failures");
        require(failed == 0, "nonnegative Ground polygonization contract");
    }

    static void runNative() {
        var sdk = RGN.loadDefault();
        int standalone = 0, published = 0, routes = 0;
        for (var partition : GroundRegionPartitioning.values()) {
            var base = GroundNavigationConfig.defaults().withRegionPartitioning(partition);
            for (float scale : new float[] {1, 4}) {
                for (boolean swapAxes : new boolean[] {false, true}) {
                    float x = -17 * scale, y = 31 * scale, z = 5 * scale;
                    float width = (swapAxes ? 16 : 24) * scale;
                    float depth = (swapAxes ? 24 : 16) * scale;
                    var floor = new TriangleMesh(new float[] {
                        x, y, z, x + width, y + depth, z, x, y + depth, z, x, y, z, x + width, y, z, x + width,
                        y + depth, z
                    });
                    var bounds =
                            new Bounds3(new Vec3(x, y, z - 2 * scale), new Vec3(x + width, y + depth, z + 6 * scale));
                    var start = new Vec3(x + 3 * scale, y + 3 * scale, z);
                    var goal = new Vec3(x + width - 3 * scale, y + depth - 3 * scale, z);
                    for (int mode = 0; mode < 4; ++mode) {
                        float edge = mode == 1 ? base.maximumEdgeLength() * scale : mode == 3 ? -0.F : 0.F;
                        float error = mode == 0 ? base.maximumEdgeError() : mode == 3 ? -0.F : 0.F;
                        var config = configuration(base, scale, edge, error, Constructor.COMPLETE);
                        try (var ground = sdk.createGroundNavigation(floor, bounds, config);
                                var forward = ground.findPath(PathQuery.between(start, goal));
                                var reverse = ground.findPath(PathQuery.between(goal, start))) {
                            require(
                                    ground.info().polygonCount() > 0
                                            && forward.pointCount() >= 2
                                            && reverse.pointCount() >= 2,
                                    "zero polygonization must retain both routes: " + partition + "/" + scale + "/"
                                            + mode);
                            ++standalone;
                            routes += 2;
                        }
                        try (var engine = sdk.createNavigationEngine()) {
                            var region = engine.geometry()
                                    .ground(
                                            floor,
                                            bounds,
                                            setup -> setup.settings(config)
                                                    .maximumEdgeLength(edge)
                                                    .maximumEdgeError(error));
                            require(
                                    region.domain() == NavigationDomains.GROUND,
                                    "callback setup must publish through the existing Ground owner");
                            ++published;
                        }
                    }
                }
            }
        }
        System.out.println("Ground zero polygonization FFM: " + standalone + " standalone builds, " + published
                + " Engine publications, " + routes + " route directions");
    }

    private static GroundNavigationConfig configuration(
            GroundNavigationConfig base, float scale, float edge, float error, Constructor constructor) {
        return switch (constructor) {
            case COMPLETE ->
                new GroundNavigationConfig(
                        base.cellSize() * scale,
                        base.cellHeight() * scale,
                        base.maximumWalkableSlopeDegrees(),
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
                        base.maximumVerticesPerPolygon(),
                        base.detailSampleDistance(),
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
                        base.regionPartitioning(),
                        base.maximumInspectionCells());
            case NO_INSPECTION ->
                new GroundNavigationConfig(
                        base.cellSize() * scale,
                        base.cellHeight() * scale,
                        base.maximumWalkableSlopeDegrees(),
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
                        base.maximumVerticesPerPolygon(),
                        base.detailSampleDistance(),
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
                        base.regionPartitioning());
            case LEGACY ->
                new GroundNavigationConfig(
                        base.cellSize() * scale,
                        base.cellHeight() * scale,
                        base.maximumWalkableSlopeDegrees(),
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
                        base.maximumVerticesPerPolygon(),
                        base.detailSampleDistance(),
                        base.detailSampleMaximumError(),
                        base.spanMergeThreshold(),
                        base.maximumTriangles(),
                        base.maximumCellCount(),
                        base.maximumPathPolygons(),
                        base.maximumStraightPathPoints(),
                        0);
        };
    }

    private static void require(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}

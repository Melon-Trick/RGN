package fr.vriege.rgn;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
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
import fr.vriege.rgn.runtime.NativeException;
import fr.vriege.rgn.runtime.NativeStatus;
import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStreamReader;
import java.io.UncheckedIOException;
import java.lang.foreign.Arena;
import java.nio.charset.StandardCharsets;
import java.util.LinkedHashMap;
import java.util.Map;
import java.util.Objects;

/** Mathematical value invariants and actual native capabilities are separate contracts. */
final class JavaGroundDomainBoundsTest {
    private JavaGroundDomainBoundsTest() {}

    private record Bound(double minimum, double maximum, boolean maximumExclusive) {}

    static void runContracts() {
        var base = GroundNavigationConfig.defaults();
        int cases = 0, failures = 0;
        for (var constructor : JavaGroundConfigFixture.Constructor.values()) {
            for (float slope : new float[] {0.F, -0.F, 45.F, Math.nextDown(90.F)}) {
                ++cases;
                var value = JavaGroundConfigFixture.configuration(
                        base,
                        1,
                        base.maximumEdgeLength(),
                        base.maximumEdgeError(),
                        slope,
                        base.maximumVerticesPerPolygon(),
                        base.maximumStraightPathPoints(),
                        constructor);
                require(
                        Float.floatToRawIntBits(value.maximumWalkableSlopeDegrees()) == Float.floatToRawIntBits(slope),
                        "valid slope must be retained exactly");
            }
            for (float slope : new float[] {
                -1.F,
                -Float.MIN_VALUE,
                90.F,
                Math.nextUp(90.F),
                Float.POSITIVE_INFINITY,
                Float.NEGATIVE_INFINITY,
                Float.NaN
            }) {
                ++cases;
                try {
                    JavaGroundConfigFixture.configuration(
                            base,
                            1,
                            base.maximumEdgeLength(),
                            base.maximumEdgeError(),
                            slope,
                            base.maximumVerticesPerPolygon(),
                            base.maximumStraightPathPoints(),
                            constructor);
                    ++failures;
                    System.err.println("invalid slope accepted: " + constructor + "/" + slope);
                } catch (IllegalArgumentException expected) {
                    // A slope must remain strictly below a right angle.
                }
            }
            for (long points : new long[] {2, 3, 512}) {
                ++cases;
                var value = JavaGroundConfigFixture.configuration(
                        base,
                        1,
                        base.maximumEdgeLength(),
                        base.maximumEdgeError(),
                        base.maximumWalkableSlopeDegrees(),
                        base.maximumVerticesPerPolygon(),
                        points,
                        constructor);
                require(value.maximumStraightPathPoints() == points, "explicit point budget replaced");
            }
            for (long points : new long[] {-1, 0, 1}) {
                ++cases;
                try {
                    JavaGroundConfigFixture.configuration(
                            base,
                            1,
                            base.maximumEdgeLength(),
                            base.maximumEdgeError(),
                            base.maximumWalkableSlopeDegrees(),
                            base.maximumVerticesPerPolygon(),
                            points,
                            constructor);
                    ++failures;
                    System.err.println("invalid endpoint budget accepted: " + constructor + "/" + points);
                } catch (IllegalArgumentException expected) {
                    // A route's representation must hold both start and goal.
                }
            }
        }
        System.out.println("Ground mathematical bounds: " + cases + " cases, " + failures + " failures");
        require(failures == 0, "Java Ground mathematical bounds");
    }

    static void runNative() {
        var bounds = catalog();
        var polygon = bounds.get("maximumVerticesPerPolygon");
        var angle = bounds.get("maximumWalkableSlopeDegrees");
        var points = bounds.get("maximumStraightPathPoints");
        require(angle.maximumExclusive(), "angular catalog bound must describe the open native endpoint");
        float slope = Math.nextDown((float) angle.maximum());
        int builds = 0, routes = 0, refused = 0, publications = 0, transported = 0, outputRefused = 0;
        var sdk = RGN.loadDefault();
        for (var partition : GroundRegionPartitioning.values()) {
            var base = GroundNavigationConfig.defaults().withRegionPartitioning(partition);
            for (float scale : new float[] {1, 4}) {
                float x = -17 * scale, y = 31 * scale, z = 5 * scale;
                var floor = new TriangleMesh(new float[] {
                    x,
                    y,
                    z,
                    x + 24 * scale,
                    y + 16 * scale,
                    z,
                    x,
                    y + 16 * scale,
                    z,
                    x,
                    y,
                    z,
                    x + 24 * scale,
                    y,
                    z,
                    x + 24 * scale,
                    y + 16 * scale,
                    z
                });
                var region = new Bounds3(
                        new Vec3(x, y, z - 2 * scale), new Vec3(x + 24 * scale, y + 16 * scale, z + 6 * scale));
                var start = new Vec3(x + 3 * scale, y + 3 * scale, z);
                // Minimum capacity is feasible inside one surface sample, without skipping portals.
                var goal = new Vec3(start.x() + base.cellSize() * scale * .25F, start.y(), z);
                var longGoal = new Vec3(x + 21 * scale, y + 13 * scale, z);
                for (int vertices = (int) polygon.minimum(); vertices <= (int) polygon.maximum(); ++vertices) {
                    var config = policy(base, scale, slope, vertices, (long) points.minimum());
                    try (var arena = Arena.ofConfined()) {
                        var bytes = arena.allocate(NativeAbi.Size.GROUND_SETTINGS, JAVA_LONG.byteAlignment());
                        NativeGroundCodec.writeGroundConfig(bytes, config);
                        require(
                                bytes.get(JAVA_INT, NativeAbi.GroundSettings.MAXIMUM_VERTICES_PER_POLYGON) == vertices
                                        && bytes.get(JAVA_LONG, NativeAbi.GroundSettings.MAXIMUM_STRAIGHT_PATH_POINTS)
                                                == (long) points.minimum()
                                        && Float.floatToRawIntBits(bytes.get(
                                                        JAVA_FLOAT, NativeAbi.GroundSettings.MAXIMUM_WALKABLE_SLOPE))
                                                == Float.floatToRawIntBits(slope),
                                "codec must retain catalog-derived constraints without restoring defaults");
                        ++transported;
                    }
                    try (var ground = sdk.createGroundNavigation(floor, region, config)) {
                        try (var forward = ground.findPath(PathQuery.between(start, goal));
                                var reverse = ground.findPath(PathQuery.between(goal, start))) {
                            require(
                                    forward.pointCount() == 2 && reverse.pointCount() == 2,
                                    "the minimum endpoint budget must remain usable for a short route");
                            routes += 2;
                        }
                        for (boolean reverse : new boolean[] {false, true}) {
                            try (var path = ground.findPath(
                                    reverse
                                            ? PathQuery.between(longGoal, start)
                                            : PathQuery.between(start, longGoal))) {
                                throw new AssertionError("required output was skipped: " + path.pointCount());
                            } catch (NativeException failure) {
                                require(
                                        failure.status() == NativeStatus.BUDGET_EXCEEDED,
                                        "genuine output refusal changed category");
                                ++outputRefused;
                            }
                        }
                        ++builds;
                    }
                }
                var unsupported = policy(base, scale, slope, (int) polygon.maximum() + 1, (long) points.minimum());
                try (var ground = sdk.createGroundNavigation(floor, region, unsupported)) {
                    throw new AssertionError("catalog misses a supported polygon capacity: "
                            + ground.info().polygonCount());
                } catch (NativeException failure) {
                    require(
                            failure.status() == NativeStatus.INVALID_ARGUMENT,
                            "native capability refusal changed category");
                    ++refused;
                }
                var config = policy(base, scale, slope, (int) polygon.maximum(), (long) points.minimum());
                try (var engine = sdk.createNavigationEngine()) {
                    var published = engine.geometry().ground(floor, region, setup -> setup.settings(config));
                    require(
                            published.domain() == NavigationDomains.GROUND,
                            "Engine setup must retain the native domain");
                    ++publications;
                }
            }
        }
        System.out.println(
                "Ground catalog/native bounds: " + builds + " builds, " + routes + " route directions, " + refused
                        + " native refusals, " + publications + " Engine publications, " + transported + " transports, "
                        + outputRefused + " genuine output refusals");
    }

    private static GroundNavigationConfig policy(
            GroundNavigationConfig base, float scale, float slope, int vertices, long points) {
        return JavaGroundConfigFixture.configuration(
                base,
                scale,
                base.maximumEdgeLength() * scale,
                base.maximumEdgeError(),
                slope,
                vertices,
                points,
                JavaGroundConfigFixture.Constructor.COMPLETE);
    }

    private static Map<String, Bound> catalog() {
        var result = new LinkedHashMap<String, Bound>();
        try (var reader = new BufferedReader(new InputStreamReader(
                Objects.requireNonNull(
                        JavaGroundDomainBoundsTest.class.getResourceAsStream("/ground_configuration_bounds.csv")),
                StandardCharsets.UTF_8))) {
            require("field,minimum,maximum,maximum_exclusive".equals(reader.readLine()), "catalog fixture header");
            for (String line; (line = reader.readLine()) != null; ) {
                String[] fields = line.split(",");
                require(fields.length == 4, "catalog fixture width");
                var previous = result.put(
                        fields[0],
                        new Bound(
                                Double.parseDouble(fields[1]),
                                Double.parseDouble(fields[2]),
                                Boolean.parseBoolean(fields[3])));
                require(previous == null, "duplicate catalog fixture field");
            }
        } catch (IOException failure) {
            throw new UncheckedIOException(failure);
        }
        require(result.size() == 3, "all three bounds must come from the owning catalog");
        return result;
    }

    private static void require(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}

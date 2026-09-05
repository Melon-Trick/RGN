package fr.vriege.beyondthestar.platform.minecraft.presentation.navigation;

import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshDebugSnapshot;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshLink;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshPolygon;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshTile;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldRenderDepth;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldScene;
import java.util.ArrayList;
import java.util.List;

/** Composes the native mesh snapshot without leaking rendering policy into event state handling. */
final class NavigationMeshSceneComposer {
    static final int CORRIDOR_COLOR = 0xFFE8FFFF;
    static final int START_COLOR = 0xFF66FF66;
    static final int GOAL_COLOR = 0xFFFFD166;

    private static final int TILE_COLOR = 0x303F51B5;
    private static final int POLYGON_COLOR = 0x8068D8FF;
    private static final int EXPLORED_COLOR = 0xB0B388FF;
    private static final int FRONTIER_COLOR = 0xFFFF5D73;
    private static final int OFF_MESH_LINK_COLOR = 0x909C7BFF;
    private static final int CORRIDOR_LINK_COLOR = 0xFFFF9F43;
    private static final int DETACHED_LINK_COLOR = 0xFFFF3D71;
    private static final int ATTACHED_ENDPOINT_COLOR = 0xFFFFC857;
    private static final int HIGH_OFF_MESH_LINK_BUDGET = 512;
    private static final int HIGH_DETACHED_LINK_BUDGET = 128;
    private static final double MEDIUM_POLYGON_RADIUS_SQUARED = 6.25;
    private static final double HIGH_POLYGON_RADIUS_SQUARED = 100.0;
    private static final double HIGH_LINK_ROUTE_RADIUS_SQUARED = 36.0;

    private NavigationMeshSceneComposer() {}

    static void append(
            WorldScene.Builder scene,
            NavigationMeshDebugSnapshot mesh,
            boolean detailed,
            List<WorldVector> route,
            boolean hasSelectedCorridors) {
        if (mesh == null || (hasSelectedCorridors && !detailed)) {
            return;
        }
        List<WorldVector> focus = NavigationRenderFocus.path(route, mesh);
        appendTiles(scene, mesh.tiles(), focus);
        for (NavigationMeshPolygon polygon : mesh.polygons()) {
            if (hasSelectedCorridors && polygon.corridor()) {
                continue;
            }
            double radiusSquared = detailed ? HIGH_POLYGON_RADIUS_SQUARED : MEDIUM_POLYGON_RADIUS_SQUARED;
            if (NavigationRenderFocus.polygonDistanceSquared(polygon, focus) > radiusSquared) {
                continue;
            }
            appendPolygon(scene, polygon, detailed);
        }
        appendLinks(scene, mesh, detailed, focus, hasSelectedCorridors);
        appendProjectionAnchors(scene, mesh);
    }

    private static void appendTiles(WorldScene.Builder scene, List<NavigationMeshTile> tiles, List<WorldVector> focus) {
        for (NavigationMeshTile tile : tiles) {
            if (!NavigationRenderFocus.tileNearPath(tile, focus, 2.5)) {
                continue;
            }
            double height = NavigationRenderFocus.tileFocusHeight(tile, focus);
            WorldVector minimum = new WorldVector(
                    tile.minimum().x(), height - 0.04, tile.minimum().z());
            WorldVector maximum = new WorldVector(
                    tile.maximum().x(), height + 0.04, tile.maximum().z());
            scene.box(minimum, maximum, TILE_COLOR, 0.75F, WorldRenderDepth.DEPTH_TESTED);
        }
    }

    private static void appendPolygon(WorldScene.Builder scene, NavigationMeshPolygon polygon, boolean detailed) {
        if (!detailed && !polygon.corridor() && !polygon.start() && !polygon.goal() && !polygon.frontier()) {
            return;
        }
        List<WorldVector> boundary = liftedClosedBoundary(polygon);
        int color = polygonColor(polygon);
        float width = polygon.corridor() ? 3.25F : polygon.frontier() ? 2.5F : 0.9F;
        WorldRenderDepth depth = polygon.corridor() || polygon.frontier()
                ? WorldRenderDepth.ALWAYS_ON_TOP
                : WorldRenderDepth.DEPTH_TESTED;
        scene.polyline(boundary, color, width, depth);
        if (polygon.start() || polygon.goal()) {
            scene.marker(
                    center(polygon),
                    polygon.start() ? START_COLOR : GOAL_COLOR,
                    0.28F,
                    2.5F,
                    WorldRenderDepth.ALWAYS_ON_TOP);
        }
        if (polygon.frontier()) {
            WorldVector center = center(polygon);
            scene.marker(center, FRONTIER_COLOR, 0.18F, 2.0F, WorldRenderDepth.ALWAYS_ON_TOP)
                    .line(
                            center,
                            center.add(new WorldVector(0.0, 2.75, 0.0)),
                            FRONTIER_COLOR,
                            1.75F,
                            WorldRenderDepth.ALWAYS_ON_TOP);
        }
    }

    private static void appendLinks(
            WorldScene.Builder scene,
            NavigationMeshDebugSnapshot mesh,
            boolean detailed,
            List<WorldVector> focus,
            boolean hasSelectedCorridors) {
        List<NavigationMeshLink> links = mesh.links();
        if (!detailed) {
            links.stream()
                    .filter(NavigationMeshLink::corridor)
                    .filter(link -> isRelevantToRoute(link, focus))
                    .forEach(link -> appendLink(scene, link, true));
            return;
        }
        List<NavigationMeshLink> relevantLinks = links.stream()
                .filter(link -> !hasSelectedCorridors || !link.corridor())
                .filter(link -> isRelevantToRoute(link, focus))
                .toList();
        int regularCount = (int) relevantLinks.stream()
                .filter(link -> !link.corridor() && (!link.attachmentKnown() || link.fullyAttached()))
                .count();
        int detachedCount = (int) relevantLinks.stream()
                .filter(link -> link.attachmentKnown() && !link.fullyAttached())
                .count();
        int regularStride = Math.max(1, (regularCount + HIGH_OFF_MESH_LINK_BUDGET - 1) / HIGH_OFF_MESH_LINK_BUDGET);
        int detachedStride = Math.max(1, (detachedCount + HIGH_DETACHED_LINK_BUDGET - 1) / HIGH_DETACHED_LINK_BUDGET);
        int regularIndex = 0;
        int detachedIndex = 0;
        for (NavigationMeshLink link : relevantLinks) {
            if (link.attachmentKnown() && !link.fullyAttached()) {
                if (detachedIndex++ % detachedStride == 0) {
                    appendLink(scene, link, false);
                }
                continue;
            }
            if (link.corridor()) {
                appendLink(scene, link, true);
                continue;
            }
            boolean selected = regularIndex % regularStride == 0;
            regularIndex++;
            if (selected) {
                appendLink(scene, link, false);
            }
        }
    }

    private static boolean isRelevantToRoute(NavigationMeshLink link, List<WorldVector> focus) {
        WorldVector midpoint = link.start().add(link.end()).multiply(0.5);
        return NavigationRenderFocus.distanceSquared(midpoint, focus) <= HIGH_LINK_ROUTE_RADIUS_SQUARED;
    }

    private static void appendLink(WorldScene.Builder scene, NavigationMeshLink link, boolean used) {
        int subdivisions = used ? 18 : 10;
        double horizontalDistance = Math.hypot(
                link.end().x() - link.start().x(), link.end().z() - link.start().z());
        double arcHeight = Math.max(0.45, Math.min(2.2, horizontalDistance * 0.22));
        List<WorldVector> arc = new ArrayList<>(subdivisions + 1);
        for (int index = 0; index <= subdivisions; index++) {
            double alpha = (double) index / subdivisions;
            double inverse = 1.0 - alpha;
            arc.add(new WorldVector(
                    link.start().x() * inverse + link.end().x() * alpha,
                    link.start().y() * inverse + link.end().y() * alpha + 4.0 * alpha * inverse * arcHeight,
                    link.start().z() * inverse + link.end().z() * alpha));
        }
        boolean detached = link.attachmentKnown() && !link.fullyAttached();
        int color = detached ? DETACHED_LINK_COLOR : used ? CORRIDOR_LINK_COLOR : OFF_MESH_LINK_COLOR;
        float width = detached ? 2.25F : used ? 4.0F : 1.0F;
        WorldRenderDepth depth = used || detached ? WorldRenderDepth.ALWAYS_ON_TOP : WorldRenderDepth.DEPTH_TESTED;
        scene.polyline(arc, color, width, depth);
        if (detached) {
            scene.marker(
                            link.start(),
                            link.startAttached() ? ATTACHED_ENDPOINT_COLOR : DETACHED_LINK_COLOR,
                            link.startAttached() ? 0.14F : 0.24F,
                            2.25F,
                            depth)
                    .marker(
                            link.end(),
                            link.endAttached() ? ATTACHED_ENDPOINT_COLOR : DETACHED_LINK_COLOR,
                            link.endAttached() ? 0.14F : 0.24F,
                            2.25F,
                            depth);
        }
        if (used) {
            scene.marker(link.start(), CORRIDOR_LINK_COLOR, 0.2F, 2.0F, depth)
                    .arrow(arc.get(arc.size() - 2), link.end(), CORRIDOR_LINK_COLOR, 3.0F, depth)
                    .marker(link.end(), GOAL_COLOR, 0.2F, 2.0F, depth);
        }
    }

    private static void appendProjectionAnchors(WorldScene.Builder scene, NavigationMeshDebugSnapshot mesh) {
        mesh.projectedStart().ifPresent(projected -> {
            scene.marker(projected, START_COLOR, 0.22F, 2.0F, WorldRenderDepth.ALWAYS_ON_TOP);
            if (!projected.equals(mesh.queryStart())) {
                scene.arrow(mesh.queryStart(), projected, START_COLOR, 1.5F, WorldRenderDepth.ALWAYS_ON_TOP);
            }
        });
        mesh.projectedGoal().ifPresent(projected -> {
            scene.marker(projected, GOAL_COLOR, 0.22F, 2.0F, WorldRenderDepth.ALWAYS_ON_TOP);
            if (!projected.equals(mesh.queryGoal())) {
                scene.arrow(mesh.queryGoal(), projected, GOAL_COLOR, 1.5F, WorldRenderDepth.ALWAYS_ON_TOP);
            }
        });
    }

    private static List<WorldVector> liftedClosedBoundary(NavigationMeshPolygon polygon) {
        List<WorldVector> result = new ArrayList<>(polygon.vertices().size() + 1);
        double height = polygon.corridor() ? 0.075 : 0.035;
        polygon.vertices().forEach(vertex -> result.add(lift(vertex, height)));
        result.add(result.getFirst());
        return result;
    }

    private static WorldVector lift(WorldVector vector, double height) {
        return new WorldVector(vector.x(), vector.y() + height, vector.z());
    }

    private static WorldVector center(NavigationMeshPolygon polygon) {
        WorldVector sum = WorldVector.ZERO;
        for (WorldVector vertex : polygon.vertices()) {
            sum = sum.add(vertex);
        }
        return sum.multiply(1.0 / polygon.vertices().size());
    }

    private static int polygonColor(NavigationMeshPolygon polygon) {
        if (polygon.start()) {
            return START_COLOR;
        }
        if (polygon.goal()) {
            return GOAL_COLOR;
        }
        if (polygon.frontier()) {
            return FRONTIER_COLOR;
        }
        if (polygon.corridor()) {
            return CORRIDOR_COLOR;
        }
        return polygon.explored() ? EXPLORED_COLOR : POLYGON_COLOR;
    }
}

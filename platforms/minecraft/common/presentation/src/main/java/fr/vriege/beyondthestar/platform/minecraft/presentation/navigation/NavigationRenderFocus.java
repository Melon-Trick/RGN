package fr.vriege.beyondthestar.platform.minecraft.presentation.navigation;

import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshDebugSnapshot;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshPolygon;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshTile;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.List;

/** Shared spatial focus used to keep every navigation debug layer aligned with the visible route. */
final class NavigationRenderFocus {
    private NavigationRenderFocus() {}

    static List<WorldVector> path(List<WorldVector> route, NavigationMeshDebugSnapshot mesh) {
        if (route.size() >= 2) {
            return route;
        }
        return mesh == null ? List.of() : List.of(mesh.queryStart(), mesh.queryGoal());
    }

    static double distanceSquared(WorldVector point, List<WorldVector> path) {
        if (path.isEmpty()) {
            return Double.POSITIVE_INFINITY;
        }
        if (path.size() == 1) {
            return point.subtract(path.getFirst()).lengthSquared();
        }
        double closest = Double.POSITIVE_INFINITY;
        for (int index = 1; index < path.size(); ++index) {
            closest = Math.min(closest, distanceToSegmentSquared(point, path.get(index - 1), path.get(index)));
        }
        return closest;
    }

    static double polygonDistanceSquared(NavigationMeshPolygon polygon, List<WorldVector> path) {
        double closest = distanceSquared(center(polygon.vertices()), path);
        for (WorldVector vertex : polygon.vertices()) {
            closest = Math.min(closest, distanceSquared(vertex, path));
        }
        return closest;
    }

    static boolean tileNearPath(NavigationMeshTile tile, List<WorldVector> path, double padding) {
        WorldVector center = tile.minimum().add(tile.maximum()).multiply(0.5);
        double halfWidth = (tile.maximum().x() - tile.minimum().x()) * 0.5;
        double halfDepth = (tile.maximum().z() - tile.minimum().z()) * 0.5;
        double reach = Math.hypot(halfWidth, halfDepth) + padding;
        return horizontalDistanceSquared(center, path) <= reach * reach;
    }

    static double tileFocusHeight(NavigationMeshTile tile, List<WorldVector> path) {
        WorldVector center = tile.minimum().add(tile.maximum()).multiply(0.5);
        WorldVector nearest = nearestHorizontalPoint(center, path);
        return nearest == null ? center.y() : nearest.y();
    }

    private static double horizontalDistanceSquared(WorldVector point, List<WorldVector> path) {
        WorldVector nearest = nearestHorizontalPoint(point, path);
        if (nearest == null) {
            return Double.POSITIVE_INFINITY;
        }
        double x = point.x() - nearest.x();
        double z = point.z() - nearest.z();
        return x * x + z * z;
    }

    private static WorldVector nearestHorizontalPoint(WorldVector point, List<WorldVector> path) {
        if (path.isEmpty()) {
            return null;
        }
        WorldVector closest = path.getFirst();
        double closestSquared = horizontalSquared(point, closest);
        for (int index = 1; index < path.size(); ++index) {
            WorldVector start = path.get(index - 1);
            WorldVector end = path.get(index);
            double x = end.x() - start.x();
            double z = end.z() - start.z();
            double lengthSquared = x * x + z * z;
            double alpha = lengthSquared <= 1.0E-9
                    ? 0.0
                    : Math.clamp(((point.x() - start.x()) * x + (point.z() - start.z()) * z) / lengthSquared, 0.0, 1.0);
            WorldVector candidate = start.add(end.subtract(start).multiply(alpha));
            double candidateSquared = horizontalSquared(point, candidate);
            if (candidateSquared < closestSquared) {
                closest = candidate;
                closestSquared = candidateSquared;
            }
        }
        return closest;
    }

    private static double distanceToSegmentSquared(
            WorldVector point, WorldVector segmentStart, WorldVector segmentEnd) {
        WorldVector segment = segmentEnd.subtract(segmentStart);
        double lengthSquared = segment.lengthSquared();
        if (lengthSquared <= 1.0E-9) {
            return point.subtract(segmentStart).lengthSquared();
        }
        double alpha = Math.clamp(point.subtract(segmentStart).dot(segment) / lengthSquared, 0.0, 1.0);
        return point.subtract(segmentStart.add(segment.multiply(alpha))).lengthSquared();
    }

    private static double horizontalSquared(WorldVector first, WorldVector second) {
        double x = first.x() - second.x();
        double z = first.z() - second.z();
        return x * x + z * z;
    }

    private static WorldVector center(List<WorldVector> points) {
        WorldVector sum = WorldVector.ZERO;
        for (WorldVector point : points) {
            sum = sum.add(point);
        }
        return sum.multiply(1.0 / points.size());
    }
}

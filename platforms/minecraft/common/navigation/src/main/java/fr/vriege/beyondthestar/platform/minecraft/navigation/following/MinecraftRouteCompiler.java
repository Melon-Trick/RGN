package fr.vriege.beyondthestar.platform.minecraft.navigation.following;

import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.query.PathPoint;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementRoutePoint;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.PlayerMovementCapabilities;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementContext;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementExecutionPlan;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementPhysics;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementPrimitiveRegistry;
import java.util.List;
import java.util.Objects;

/** Canonical boundary between native geometric routes and executable Minecraft movement. */
public final class MinecraftRouteCompiler {
    private MinecraftRouteCompiler() {}

    /** Converts native coordinates and validates every edge against current Minecraft physics. */
    public static CompiledRoute compile(
            NavigationPath path, float agentRadius, PlayerMovementCapabilities capabilities) {
        Objects.requireNonNull(path, "path");
        Objects.requireNonNull(capabilities, "capabilities");
        return compilePoints(path.points(), agentRadius, capabilities);
    }

    /** Compiles already materialized native points; exposed for replay and deterministic tests. */
    public static CompiledRoute compilePoints(
            List<PathPoint> points, float agentRadius, PlayerMovementCapabilities capabilities) {
        Objects.requireNonNull(points, "points");
        Objects.requireNonNull(capabilities, "capabilities");
        List<MovementRoutePoint> route = toMovementRoute(points, agentRadius);
        MovementExecutionPlan plan = compileRoute(route, capabilities);
        return new CompiledRoute(route, plan);
    }

    /** Compiles an already converted host route through the canonical Minecraft primitives. */
    public static MovementExecutionPlan compileRoute(
            List<MovementRoutePoint> route, PlayerMovementCapabilities capabilities) {
        Objects.requireNonNull(route, "route");
        Objects.requireNonNull(capabilities, "capabilities");
        return MovementExecutionPlan.compileRoute(
                route,
                MovementPrimitiveRegistry.vanillaGround(),
                new MovementContext(MovementPhysics.from(capabilities)));
    }

    /** Converts a native route to the host coordinate system without changing its topology. */
    public static List<MovementRoutePoint> toMovementRoute(NavigationPath path, float agentRadius) {
        Objects.requireNonNull(path, "path");
        return toMovementRoute(path.points(), agentRadius);
    }

    private static List<MovementRoutePoint> toMovementRoute(List<PathPoint> points, float agentRadius) {
        if (!Float.isFinite(agentRadius) || agentRadius < 0.0F) {
            throw new IllegalArgumentException("agentRadius must be finite and nonnegative");
        }
        return points.stream()
                .map(point -> toMovementRoutePoint(point, agentRadius))
                .toList();
    }

    private static MovementRoutePoint toMovementRoutePoint(PathPoint point, float agentRadius) {
        WorldVector position = new WorldVector(
                point.position().x(), point.position().z(), point.position().y());
        return new MovementRoutePoint(
                position, Math.max(0.0, point.clearance() - agentRadius), Math.max(0.0, point.recommendedSpeed()));
    }

    /** Immutable route plus the physical execution plan proven to accept every edge. */
    public record CompiledRoute(List<MovementRoutePoint> route, MovementExecutionPlan executionPlan) {
        public CompiledRoute {
            route = List.copyOf(Objects.requireNonNull(route, "route"));
            Objects.requireNonNull(executionPlan, "executionPlan");
        }
    }
}

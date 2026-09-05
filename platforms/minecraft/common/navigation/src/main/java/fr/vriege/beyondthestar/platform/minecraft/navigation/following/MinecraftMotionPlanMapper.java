package fr.vriege.beyondthestar.platform.minecraft.navigation.following;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlan;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlanSegment;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementMode;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementPlanSegment;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.PlayerMovementCapabilities;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementPhysics;
import java.util.ArrayList;
import java.util.List;

/** Copies native route order and explicit departures for diagnostics; never rewrites the route. */
public final class MinecraftMotionPlanMapper {
    private MinecraftMotionPlanMapper() {}

    public static List<WorldVector> route(NavigationPath path) {
        return path.points().stream().map(point -> point(point.position())).toList();
    }

    /** Validates only selected physical actions, not ordinary edges inside certified native spans. */
    public static List<MovementPlanSegment> segments(MotionPlan plan, PlayerMovementCapabilities capabilities) {
        MovementPhysics physics = MovementPhysics.from(capabilities);
        List<WorldVector> route;
        try (NavigationPath source = plan.sourcePath()) {
            route = route(source);
        }
        List<MovementPlanSegment> result = new ArrayList<>();
        long count = plan.segmentCount();
        for (long index = 0; index < count; index++) {
            try (MotionPlanSegment segment = plan.segment(index)) {
                int first = Math.toIntExact(segment.info().firstPathPoint());
                int last = Math.toIntExact(segment.info().lastPathPoint());
                for (int point = first; point < last; point++) {
                    if (!route.get(point).equals(route.get(point + 1))) {
                        result.add(new MovementPlanSegment(
                                result.size(), route.get(point), route.get(point + 1), MovementMode.WALK));
                    }
                }
            }
            plan.departure(index)
                    .filter(action -> !action.takeoff().equals(action.landing()))
                    .ifPresent(action -> result.add(new MovementPlanSegment(
                            result.size(),
                            point(action.takeoff()),
                            point(action.landing()),
                            action.action() == 0 && action.providerLink().isEmpty()
                                    ? MovementMode.WALK
                                    : GroundLinkExecution.mode(action, physics))));
        }
        return List.copyOf(result);
    }

    private static WorldVector point(Vec3 point) {
        return new WorldVector(point.x(), point.z(), point.y());
    }
}

package fr.vriege.beyondthestar.platform.minecraft.navigation.following;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlan;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlanSegment;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlanStatus;
import fr.vriege.beyondthestar.platform.minecraft.contract.config.MinecraftNavigationSettings;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementMode;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementPlanSegment;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.PlayerMovementCapabilities;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementPhysics;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.CancellationException;

/** Samples native curves on the planning worker. Display chords are not collision certificates. */
public final class MinecraftMotionPlanMapper {
    private MinecraftMotionPlanMapper() {}

    private static List<WorldVector> route(NavigationPath path) {
        return path.points().stream().map(point -> point(point.position())).toList();
    }

    public record Preview(List<WorldVector> route, List<MovementPlanSegment> segments, boolean truncated) {
        public Preview {
            route = List.copyOf(route);
            segments = List.copyOf(segments);
        }
    }

    /** Copies discrete fallbacks exactly; never invents a curve across a departure or a budget gap. */
    public static Preview capture(
            MotionPlan plan, PlayerMovementCapabilities capabilities, MinecraftNavigationSettings.Preview settings) {
        MovementPhysics physics = MovementPhysics.from(capabilities);
        List<WorldVector> route;
        try (NavigationPath source = plan.sourcePath()) {
            route = route(source);
        }
        List<MovementPlanSegment> result = new ArrayList<>();
        int remaining = settings.maximumPoints();
        long count = plan.segmentCount();
        for (long index = 0; index < count; index++) {
            if (Thread.currentThread().isInterrupted()) {
                throw new CancellationException("motion preview cancelled");
            }
            try (MotionPlanSegment segment = plan.segment(index)) {
                int first = Math.toIntExact(segment.info().firstPathPoint());
                int last = Math.toIntExact(segment.info().lastPathPoint());
                var info = segment.plan().info();
                boolean certified = info.status() == MotionPlanStatus.CERTIFIED_GROUND
                        || info.status() == MotionPlanStatus.CERTIFIED_PROVIDER;
                long intervals = certified
                        ? (long) Math.ceil(info.curve().length() / (double) settings.sampleDistance())
                        : last - first;
                if (intervals > 0) {
                    if (remaining < 2) {
                        return new Preview(route, result, true);
                    }
                    int copiedIntervals = (int) Math.min(intervals, remaining - 1L);
                    List<WorldVector> points = new ArrayList<>(copiedIntervals + 1);
                    for (int sample = 0; sample <= copiedIntervals; ++sample) {
                        if (Thread.currentThread().isInterrupted()) {
                            throw new CancellationException("motion preview cancelled");
                        }
                        float distance = sample == intervals
                                ? info.curve().length()
                                : (float) (sample * (double) settings.sampleDistance());
                        points.add(
                                certified
                                        ? point(segment.plan().sample(distance).position())
                                        : route.get(first + sample));
                    }
                    result.add(new MovementPlanSegment(result.size(), points, MovementMode.WALK, certified));
                    remaining -= points.size();
                    if (copiedIntervals < intervals) {
                        return new Preview(route, result, true);
                    }
                }
            }
            var departure =
                    plan.departure(index).filter(action -> !action.takeoff().equals(action.landing()));
            if (departure.isPresent()) {
                if (remaining < 2) {
                    return new Preview(route, result, true);
                }
                var action = departure.orElseThrow();
                // Ground's physical executor owns the arc. These are explicit endpoints only.
                result.add(new MovementPlanSegment(
                        result.size(),
                        point(action.takeoff()),
                        point(action.landing()),
                        action.action() == 0 && action.providerLink().isEmpty()
                                ? MovementMode.WALK
                                : GroundLinkExecution.mode(action, physics)));
                remaining -= 2;
            }
        }
        return new Preview(route, result, false);
    }

    private static WorldVector point(Vec3 point) {
        return new WorldVector(point.x(), point.z(), point.y());
    }
}

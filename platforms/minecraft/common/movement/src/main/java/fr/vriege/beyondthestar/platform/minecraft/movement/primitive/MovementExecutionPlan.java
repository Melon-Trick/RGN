package fr.vriege.beyondthestar.platform.minecraft.movement.primitive;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementMode;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementPlanSegment;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementRoutePoint;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.Objects;

/** Stateful projection and primitive selection for one immutable host route. */
public final class MovementExecutionPlan {
    private static final double DUPLICATE_EPSILON_SQUARED = 1.0E-10;

    private final List<WorldVector> points;
    private final List<MovementRoutePoint> routePoints;
    private final List<MovementEvaluation> evaluations;
    private final List<MovementPlanSegment> segments;
    private final double corridorTolerance;
    private final MovementExecutionPolicy policy;
    private int cursor;

    private MovementExecutionPlan(
            List<WorldVector> points,
            List<MovementRoutePoint> routePoints,
            List<MovementEvaluation> evaluations,
            List<MovementPlanSegment> segments,
            double corridorTolerance,
            MovementExecutionPolicy policy) {
        this.points = points;
        this.routePoints = routePoints;
        this.evaluations = evaluations;
        this.segments = segments;
        this.corridorTolerance = corridorTolerance;
        this.policy = policy;
    }

    /** Compiles every directed edge through the supplied primitive registry. */
    public static MovementExecutionPlan compile(
            List<WorldVector> route, MovementPrimitiveRegistry registry, MovementContext context) {
        return compile(route, registry, context, MovementExecutionPolicy.defaults());
    }

    /** Compiles a geometric route with an explicit execution policy. */
    public static MovementExecutionPlan compile(
            List<WorldVector> route,
            MovementPrimitiveRegistry registry,
            MovementContext context,
            MovementExecutionPolicy policy) {
        Objects.requireNonNull(route, "route");
        return compileRoute(
                route.stream()
                        .map(point -> new MovementRoutePoint(point, 0.0, 0.0))
                        .toList(),
                registry,
                context,
                policy);
    }

    /** Compiles native route metadata and every directed edge through the primitive registry. */
    public static MovementExecutionPlan compileRoute(
            List<MovementRoutePoint> route, MovementPrimitiveRegistry registry, MovementContext context) {
        return compileRoute(route, registry, context, MovementExecutionPolicy.defaults());
    }

    /** Compiles native route metadata with an explicit execution policy. */
    public static MovementExecutionPlan compileRoute(
            List<MovementRoutePoint> route,
            MovementPrimitiveRegistry registry,
            MovementContext context,
            MovementExecutionPolicy policy) {
        Objects.requireNonNull(route, "route");
        Objects.requireNonNull(registry, "registry");
        Objects.requireNonNull(context, "context");
        Objects.requireNonNull(policy, "policy");

        List<MovementRoutePoint> routePoints = removeClosedLoops(route);
        routePoints = simplifyWalkCorridors(routePoints, registry, context, policy);
        List<WorldVector> points =
                routePoints.stream().map(MovementRoutePoint::position).toList();
        if (points.size() < 2) {
            throw new IllegalArgumentException("an execution route requires at least two distinct points");
        }
        List<MovementEvaluation> evaluations = new ArrayList<>(points.size() - 1);
        List<MovementPlanSegment> segments = new ArrayList<>(points.size() - 1);
        for (int index = 0; index + 1 < points.size(); ++index) {
            MovementSegment segment = new MovementSegment(index, points.get(index), points.get(index + 1));
            MovementEvaluation evaluation = registry.evaluate(context, segment)
                    .orElseThrow(() -> unsupportedSegment(segment, context.physics()));
            evaluations.add(evaluation);
            segments.add(new MovementPlanSegment(index, segment.from(), segment.to(), evaluation.mode()));
        }
        return new MovementExecutionPlan(
                List.copyOf(points),
                List.copyOf(routePoints),
                List.copyOf(evaluations),
                List.copyOf(segments),
                context.physics().corridorTolerance(),
                policy);
    }

    public List<MovementPlanSegment> segments() {
        return segments;
    }

    /** Projects the player onto a monotonic local route window and selects its immediate target. */
    public Guidance guide(WorldVector position) {
        Objects.requireNonNull(position, "position");
        int finalSegment = evaluations.size() - 1;
        int searchStart = Math.max(0, cursor - 1);
        int searchEnd = projectionSearchEnd(finalSegment);

        SegmentProjection closest = null;
        for (int index = searchStart; index <= searchEnd; ++index) {
            SegmentProjection candidate = project(position, index);
            if (closest == null || candidate.distanceSquared() < closest.distanceSquared()) {
                closest = candidate;
            }
        }
        if (closest == null) {
            throw new IllegalStateException("execution plan has no projectable segment");
        }
        cursor = Math.max(cursor, closest.segmentIndex());
        SegmentProjection projection = project(position, cursor);
        if (projection.fraction() >= policy.segmentAdvanceFraction() && cursor < finalSegment) {
            ++cursor;
            projection = project(position, cursor);
        }

        MovementEvaluation evaluation = evaluations.get(cursor);
        WorldVector target = executionTarget(projection);
        double horizontalX = position.x() - projection.position().x();
        double horizontalZ = position.z() - projection.position().z();
        double crossTrackError = Math.sqrt(horizontalX * horizontalX + horizontalZ * horizontalZ);
        double localTolerance = localCorridorTolerance(projection);
        return new Guidance(
                cursor, target, projection.position(), crossTrackError, crossTrackError > localTolerance, evaluation);
    }

    private WorldVector executionTarget(SegmentProjection projection) {
        MovementMode mode = evaluations.get(cursor).mode();
        if (mode == MovementMode.JUMP || mode == MovementMode.FALL) {
            WorldVector landing = points.get(cursor + 1);
            WorldVector takeoff = points.get(cursor);
            if (horizontalDistanceSquared(takeoff, landing) > DUPLICATE_EPSILON_SQUARED
                    || cursor + 2 >= points.size()) {
                return landing;
            }
            return points.get(cursor + 2);
        }
        return continuousTarget(projection);
    }

    private WorldVector continuousTarget(SegmentProjection projection) {
        if (evaluations.get(cursor).mode() != MovementMode.WALK
                || routePoints.get(cursor).availableRadius() <= 0.0) {
            return points.get(cursor + 1);
        }
        WorldVector candidate = projection.position();
        double remaining = policy.continuousLookAheadDistance();
        int segment = cursor;
        double fraction = projection.fraction();
        while (segment < evaluations.size() && evaluations.get(segment).mode() == MovementMode.WALK) {
            WorldVector from = points.get(segment);
            WorldVector to = points.get(segment + 1);
            double segmentLength = Math.sqrt(to.subtract(from).lengthSquared());
            double available = segmentLength * (1.0 - fraction);
            if (remaining <= available && segmentLength > 0.0) {
                candidate = from.add(to.subtract(from).multiply(fraction + remaining / segmentLength));
                break;
            }
            candidate = to;
            remaining -= available;
            ++segment;
            fraction = 0.0;
        }
        return chordInsideCorridor(projection.position(), candidate) ? candidate : points.get(cursor + 1);
    }

    private boolean chordInsideCorridor(WorldVector start, WorldVector end) {
        return chordInsideCorridor(
                routePoints, start, end, Math.max(0, cursor - 1), projectionSearchEnd(evaluations.size() - 1), policy);
    }

    private static boolean chordInsideCorridor(
            List<MovementRoutePoint> corridor,
            WorldVector start,
            WorldVector end,
            int firstSegment,
            int lastSegment,
            MovementExecutionPolicy policy) {
        double length = Math.sqrt(end.subtract(start).lengthSquared());
        int sampleCount = Math.max(1, (int) Math.ceil(length / policy.corridorValidationSpacing()));
        for (int sample = 0; sample <= sampleCount; ++sample) {
            double fraction = (double) sample / (double) sampleCount;
            WorldVector point = start.add(end.subtract(start).multiply(fraction));
            boolean covered = false;
            for (int index = firstSegment; index <= lastSegment; ++index) {
                MovementRoutePoint from = corridor.get(index);
                MovementRoutePoint to = corridor.get(index + 1);
                double radius = Math.min(from.availableRadius(), to.availableRadius()) - policy.corridorSafetyMargin();
                if (radius > 0.0
                        && horizontalDistanceSquaredToSegment(point, from.position(), to.position())
                                <= radius * radius) {
                    covered = true;
                    break;
                }
            }
            if (!covered) {
                return false;
            }
        }
        return true;
    }

    /**
     * Removes dense walk-only hooks before execution when the replacement chord remains inside
     * the clearance envelope supplied by the native route. Discrete steps, jumps and falls are
     * immutable barriers: Minecraft must still execute every semantic transition explicitly.
     */
    private static List<MovementRoutePoint> simplifyWalkCorridors(
            List<MovementRoutePoint> route,
            MovementPrimitiveRegistry registry,
            MovementContext context,
            MovementExecutionPolicy policy) {
        if (route.size() < 3) {
            return route;
        }

        List<MovementEvaluation> originalEvaluations = classify(route, registry, context);
        List<MovementRoutePoint> simplified = new ArrayList<>(route.size());
        int anchor = 0;
        simplified.add(route.getFirst());
        while (anchor + 1 < route.size()) {
            int selected = anchor + 1;
            int candidateLimit = anchor + 1;
            while (candidateLimit < route.size() - 1
                    && originalEvaluations.get(candidateLimit).mode() == MovementMode.WALK) {
                ++candidateLimit;
            }
            for (int candidate = candidateLimit; candidate >= anchor + 2; --candidate) {
                if (!walkOnly(originalEvaluations, anchor, candidate)) {
                    continue;
                }
                WorldVector from = route.get(anchor).position();
                WorldVector to = route.get(candidate).position();
                if (to.subtract(from).lengthSquared() <= DUPLICATE_EPSILON_SQUARED) {
                    continue;
                }
                MovementSegment direct = new MovementSegment(anchor, from, to);
                boolean walkable = registry.evaluate(context, direct)
                        .map(evaluation -> evaluation.mode() == MovementMode.WALK)
                        .orElse(false);
                if (walkable && chordInsideCorridor(route, direct.from(), direct.to(), anchor, candidate - 1, policy)) {
                    selected = candidate;
                    break;
                }
            }
            simplified.add(route.get(selected));
            anchor = selected;
        }
        return removeClosedLoops(simplified);
    }

    private static List<MovementEvaluation> classify(
            List<MovementRoutePoint> route, MovementPrimitiveRegistry registry, MovementContext context) {
        List<MovementEvaluation> result = new ArrayList<>(route.size() - 1);
        for (int index = 0; index + 1 < route.size(); ++index) {
            MovementSegment segment = new MovementSegment(
                    index, route.get(index).position(), route.get(index + 1).position());
            result.add(registry.evaluate(context, segment)
                    .orElseThrow(() -> unsupportedSegment(segment, context.physics())));
        }
        return result;
    }

    private static boolean walkOnly(List<MovementEvaluation> evaluations, int first, int pointAfterLast) {
        for (int index = first; index < pointAfterLast; ++index) {
            if (evaluations.get(index).mode() != MovementMode.WALK) {
                return false;
            }
        }
        return true;
    }

    private double localCorridorTolerance(SegmentProjection projection) {
        double from = routePoints.get(projection.segmentIndex()).availableRadius();
        double to = routePoints.get(projection.segmentIndex() + 1).availableRadius();
        double available = Math.min(from, to);
        return available > 0.0 ? Math.min(corridorTolerance, available) : corridorTolerance;
    }

    private static double horizontalDistanceSquared(WorldVector left, WorldVector right) {
        double x = left.x() - right.x();
        double z = left.z() - right.z();
        return x * x + z * z;
    }

    private static double horizontalDistanceSquaredToSegment(WorldVector point, WorldVector from, WorldVector to) {
        double segmentX = to.x() - from.x();
        double segmentZ = to.z() - from.z();
        double lengthSquared = segmentX * segmentX + segmentZ * segmentZ;
        if (lengthSquared <= DUPLICATE_EPSILON_SQUARED) {
            return horizontalDistanceSquared(point, from);
        }
        double projection = Math.clamp(
                ((point.x() - from.x()) * segmentX + (point.z() - from.z()) * segmentZ) / lengthSquared, 0.0, 1.0);
        double closestX = from.x() + segmentX * projection;
        double closestZ = from.z() + segmentZ * projection;
        double distanceX = point.x() - closestX;
        double distanceZ = point.z() - closestZ;
        return distanceX * distanceX + distanceZ * distanceZ;
    }

    private SegmentProjection project(WorldVector position, int segmentIndex) {
        WorldVector from = points.get(segmentIndex);
        WorldVector delta = points.get(segmentIndex + 1).subtract(from);
        double lengthSquared = delta.lengthSquared();
        double fraction = lengthSquared > DUPLICATE_EPSILON_SQUARED
                ? Math.clamp(position.subtract(from).dot(delta) / lengthSquared, 0.0, 1.0)
                : 0.0;
        WorldVector projected = from.add(delta.multiply(fraction));
        return new SegmentProjection(
                segmentIndex, fraction, projected, position.subtract(projected).lengthSquared());
    }

    private int projectionSearchEnd(int finalSegment) {
        int searchEnd = cursor;
        double traversed = 0.0;
        while (searchEnd < finalSegment
                && evaluations.get(searchEnd).mode() == MovementMode.WALK
                && evaluations.get(searchEnd + 1).mode() == MovementMode.WALK) {
            traversed += Math.sqrt(
                    points.get(searchEnd + 1).subtract(points.get(searchEnd)).lengthSquared());
            if (traversed > policy.projectionLookAheadDistance()) {
                break;
            }
            ++searchEnd;
        }
        return searchEnd;
    }

    /** Removes zero-net cycles before segment classification and transition-aware smoothing. */
    private static List<MovementRoutePoint> removeClosedLoops(List<MovementRoutePoint> route) {
        List<MovementRoutePoint> result = new ArrayList<>(route.size());
        Map<WorldVector, Integer> positions = new HashMap<>(route.size());
        for (MovementRoutePoint point : route) {
            Objects.requireNonNull(point, "route point");
            if (!result.isEmpty()
                    && point.position().subtract(result.getLast().position()).lengthSquared()
                            <= DUPLICATE_EPSILON_SQUARED) {
                continue;
            }
            Integer loopStart = positions.get(point.position());
            if (loopStart != null) {
                while (result.size() > loopStart + 1) {
                    positions.remove(result.removeLast().position());
                }
                continue;
            }
            positions.put(point.position(), result.size());
            result.add(point);
        }
        return result;
    }

    private static IllegalArgumentException unsupportedSegment(MovementSegment segment, MovementPhysics physics) {
        return new IllegalArgumentException(String.format(
                java.util.Locale.ROOT,
                "no movement primitive accepts route segment %d: height=%+.3f, horizontal=%.3f, "
                        + "from=(%.3f, %.3f, %.3f), to=(%.3f, %.3f, %.3f), "
                        + "limits(step=%.3f, jumpRise=%.3f, jumpDistance=%.3f, fall=%.3f, tolerance=%.3f)",
                segment.index(),
                segment.heightChange(),
                segment.horizontalDistance(),
                segment.from().x(),
                segment.from().y(),
                segment.from().z(),
                segment.to().x(),
                segment.to().y(),
                segment.to().z(),
                physics.maximumStepHeight(),
                physics.maximumJumpRise(),
                physics.maximumJumpDistance(),
                physics.maximumFallDistance(),
                physics.verticalTolerance()));
    }

    /** Active host target, corridor projection and selected physical primitive. */
    public record Guidance(
            int segmentIndex,
            WorldVector target,
            WorldVector projection,
            double crossTrackError,
            boolean corridorExceeded,
            MovementEvaluation evaluation) {}

    private record SegmentProjection(int segmentIndex, double fraction, WorldVector position, double distanceSquared) {}
}

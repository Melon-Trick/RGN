package fr.vriege.beyondthestar.internal.query;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.SearchAlgorithm;
import fr.vriege.beyondthestar.navigation.query.AsyncPathQuery;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.policy.HierarchyPolicy;
import fr.vriege.beyondthestar.navigation.query.policy.KinematicPolicy;
import fr.vriege.beyondthestar.navigation.query.policy.PathHeuristic;
import fr.vriege.beyondthestar.navigation.query.policy.PathPolicy;
import fr.vriege.beyondthestar.navigation.query.policy.PostProcessPolicy;
import fr.vriege.beyondthestar.navigation.query.policy.SearchPolicy;
import fr.vriege.beyondthestar.navigation.query.policy.TrajectoryPolicy;
import fr.vriege.beyondthestar.navigation.query.policy.TraversalPolicy;
import java.lang.foreign.MemorySegment;
import java.time.Duration;

/** Internal ABI codec owned by query. */
public final class NativeQueryCodec {
    static {
        NativeStructures.requireSupportedRuntime();
    }

    private NativeQueryCodec() {}

    public static PathQuery readPathQuery(MemorySegment source, long offset) {
        var policy = new PathPolicy(
                new SearchPolicy(
                        source.get(JAVA_INT, offset + NativeAbi.PathQuery.HEURISTIC) == 1
                                ? PathHeuristic.EUCLIDEAN
                                : PathHeuristic.MANHATTAN,
                        source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.HEURISTIC_WEIGHT),
                        source.get(JAVA_INT, offset + NativeAbi.PathQuery.CONNECTIVITY)),
                new TraversalPolicy(source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.FIXED_TRAVERSAL_COST)),
                new PostProcessPolicy(
                        source.get(JAVA_INT, offset + NativeAbi.PathQuery.SHORTCUT_PATH) != 0,
                        source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.POST_PROCESS_COST_TOLERANCE),
                        source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.CORRIDOR_SAMPLE_SPACING),
                        source.get(JAVA_LONG, offset + NativeAbi.PathQuery.MAXIMUM_CORRIDOR_CELLS)),
                new TrajectoryPolicy(
                        source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.TRAJECTORY_MAXIMUM_SPEED),
                        source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.TRAJECTORY_MAXIMUM_LATERAL_ACCELERATION)),
                new HierarchyPolicy(
                        source.get(JAVA_INT, offset + NativeAbi.PathQuery.HIERARCHY_ENABLED) != 0,
                        source.get(JAVA_LONG, offset + NativeAbi.PathQuery.HIERARCHY_MINIMUM_DISTANCE_VOXELS),
                        source.get(JAVA_LONG, offset + NativeAbi.PathQuery.HIERARCHY_MAXIMUM_EXPANDED_NODES)),
                new KinematicPolicy(
                        source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.VERTICAL_MOVEMENT_COST_MULTIPLIER),
                        source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.REVERSE_COST_MULTIPLIER),
                        source.get(JAVA_INT, offset + NativeAbi.PathQuery.REQUIRE_GOAL_DIRECTION) != 0,
                        NativeGeometry.readVec3(source, offset + NativeAbi.PathQuery.GOAL_DIRECTION),
                        source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.GOAL_DIRECTION_TOLERANCE_RADIANS)));
        return new PathQuery(
                NativeGeometry.readVec3(source, offset + NativeAbi.PathQuery.START),
                NativeGeometry.readVec3(source, offset + NativeAbi.PathQuery.GOAL),
                source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.AGENT_RADIUS),
                SearchAlgorithm.values()[source.get(JAVA_INT, offset + NativeAbi.PathQuery.ALGORITHM) - 1],
                source.get(JAVA_LONG, offset + NativeAbi.PathQuery.MAXIMUM_EXPANDED_NODES),
                source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.PREFERRED_CLEARANCE),
                source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.CLEARANCE_WEIGHT),
                source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.MAXIMUM_INTER_VOLUME_GAP),
                source.get(JAVA_INT, offset + NativeAbi.PathQuery.ALLOW_PARTIAL) != 0,
                source.get(JAVA_INT, offset + NativeAbi.PathQuery.SMOOTHING_SUBDIVISIONS),
                NativeGeometry.readVec3(source, offset + NativeAbi.PathQuery.INITIAL_DIRECTION),
                source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.MINIMUM_TURNING_RADIUS),
                source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.MAXIMUM_TURN_PER_STEP),
                source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.MAXIMUM_PITCH),
                source.get(JAVA_INT, offset + NativeAbi.PathQuery.ALLOW_REVERSE) != 0,
                policy);
    }

    public static void writePathQuery(MemorySegment target, long offset, PathQuery query) {
        target.set(JAVA_INT, offset, NativeAbi.Size.PATH_QUERY);
        target.set(JAVA_INT, offset + 4, NativeStructures.HEADER_VERSION);
        NativeGeometry.writeVec3(target, offset + NativeAbi.PathQuery.START, query.start());
        NativeGeometry.writeVec3(target, offset + NativeAbi.PathQuery.GOAL, query.goal());
        target.set(JAVA_FLOAT, offset + NativeAbi.PathQuery.AGENT_RADIUS, query.agentRadius());
        int algorithm =
                switch (query.algorithm()) {
                    case A_STAR -> 1;
                    case THETA_STAR -> 2;
                    case LAZY_THETA_STAR -> 3;
                    case KINEMATIC_A_STAR -> 4;
                    case DIJKSTRA -> 5;
                };
        target.set(JAVA_INT, offset + NativeAbi.PathQuery.ALGORITHM, algorithm);
        target.set(JAVA_LONG, offset + NativeAbi.PathQuery.MAXIMUM_EXPANDED_NODES, query.maximumExpandedNodes());
        target.set(JAVA_FLOAT, offset + NativeAbi.PathQuery.PREFERRED_CLEARANCE, query.preferredClearance());
        target.set(JAVA_FLOAT, offset + NativeAbi.PathQuery.CLEARANCE_WEIGHT, query.clearanceWeight());
        target.set(JAVA_FLOAT, offset + NativeAbi.PathQuery.MAXIMUM_INTER_VOLUME_GAP, query.maximumInterVolumeGap());
        target.set(JAVA_INT, offset + NativeAbi.PathQuery.ALLOW_PARTIAL, query.allowPartial() ? 1 : 0);
        target.set(JAVA_INT, offset + NativeAbi.PathQuery.SMOOTHING_SUBDIVISIONS, query.smoothingSubdivisions());
        NativeGeometry.writeVec3(target, offset + NativeAbi.PathQuery.INITIAL_DIRECTION, query.initialDirection());
        target.set(JAVA_FLOAT, offset + NativeAbi.PathQuery.MINIMUM_TURNING_RADIUS, query.minimumTurningRadius());
        target.set(JAVA_FLOAT, offset + NativeAbi.PathQuery.MAXIMUM_TURN_PER_STEP, query.maximumTurnRadiansPerStep());
        target.set(JAVA_FLOAT, offset + NativeAbi.PathQuery.MAXIMUM_PITCH, query.maximumPitchRadians());
        target.set(JAVA_INT, offset + NativeAbi.PathQuery.ALLOW_REVERSE, query.allowReverse() ? 1 : 0);
        target.set(
                JAVA_INT,
                offset + NativeAbi.PathQuery.HEURISTIC,
                query.policy().search().heuristic() == PathHeuristic.EUCLIDEAN ? 1 : 2);
        target.set(
                JAVA_INT,
                offset + NativeAbi.PathQuery.CONNECTIVITY,
                query.policy().search().connectivity());
        target.set(
                JAVA_FLOAT,
                offset + NativeAbi.PathQuery.HEURISTIC_WEIGHT,
                query.policy().search().heuristicWeight());
        target.set(
                JAVA_FLOAT,
                offset + NativeAbi.PathQuery.FIXED_TRAVERSAL_COST,
                query.policy().traversal().fixedTraversalCost());
        target.set(
                JAVA_INT,
                offset + NativeAbi.PathQuery.SHORTCUT_PATH,
                query.policy().postProcessing().shortcutPath() ? 1 : 0);
        target.set(
                JAVA_FLOAT,
                offset + NativeAbi.PathQuery.POST_PROCESS_COST_TOLERANCE,
                query.policy().postProcessing().costTolerance());
        target.set(
                JAVA_FLOAT,
                offset + NativeAbi.PathQuery.CORRIDOR_SAMPLE_SPACING,
                query.policy().postProcessing().corridorSampleSpacing());
        target.set(
                JAVA_LONG,
                offset + NativeAbi.PathQuery.MAXIMUM_CORRIDOR_CELLS,
                query.policy().postProcessing().maximumCorridorCells());
        target.set(
                JAVA_FLOAT,
                offset + NativeAbi.PathQuery.TRAJECTORY_MAXIMUM_SPEED,
                query.policy().trajectory().maximumSpeed());
        target.set(
                JAVA_FLOAT,
                offset + NativeAbi.PathQuery.TRAJECTORY_MAXIMUM_LATERAL_ACCELERATION,
                query.policy().trajectory().maximumLateralAcceleration());
        target.set(
                JAVA_INT,
                offset + NativeAbi.PathQuery.HIERARCHY_ENABLED,
                query.policy().hierarchy().enabled() ? 1 : 0);
        target.set(
                JAVA_LONG,
                offset + NativeAbi.PathQuery.HIERARCHY_MINIMUM_DISTANCE_VOXELS,
                query.policy().hierarchy().minimumDistanceVoxels());
        target.set(
                JAVA_LONG,
                offset + NativeAbi.PathQuery.HIERARCHY_MAXIMUM_EXPANDED_NODES,
                query.policy().hierarchy().maximumExpandedNodes());
        target.set(
                JAVA_FLOAT,
                offset + NativeAbi.PathQuery.VERTICAL_MOVEMENT_COST_MULTIPLIER,
                query.policy().kinematic().verticalMovementCostMultiplier());
        target.set(
                JAVA_FLOAT,
                offset + NativeAbi.PathQuery.REVERSE_COST_MULTIPLIER,
                query.policy().kinematic().reverseCostMultiplier());
        target.set(
                JAVA_INT,
                offset + NativeAbi.PathQuery.REQUIRE_GOAL_DIRECTION,
                query.policy().kinematic().requireGoalDirection() ? 1 : 0);
        NativeGeometry.writeVec3(
                target,
                offset + NativeAbi.PathQuery.GOAL_DIRECTION,
                query.policy().kinematic().goalDirection());
        target.set(
                JAVA_FLOAT,
                offset + NativeAbi.PathQuery.GOAL_DIRECTION_TOLERANCE_RADIANS,
                query.policy().kinematic().goalDirectionToleranceRadians());
    }

    public static void writeTraversalCosts(MemorySegment target, long offset, TraversalPolicy costs) {
        target.set(JAVA_FLOAT, offset + NativeAbi.TraversalCosts.SLOPE_WEIGHT, costs.slopeWeight());
        target.set(JAVA_FLOAT, offset + NativeAbi.TraversalCosts.ACTION_WEIGHT, costs.actionWeight());
    }

    public static void writeAsyncQuery(MemorySegment target, AsyncPathQuery query) {
        writePathQuery(target, NativeAbi.AsyncQuery.PATH, query.path());
        target.set(JAVA_INT, NativeAbi.StructureHeader.VERSION, 3);
        writeTraversalCosts(
                target, NativeAbi.AsyncQuery.COSTS, query.path().policy().traversal());
        target.set(JAVA_INT, NativeAbi.AsyncQuery.PRIORITY, query.priority());
        target.set(JAVA_LONG, NativeAbi.AsyncQuery.MAXIMUM_QUEUE_WAIT, milliseconds(query.maximumQueueWait()));
        target.set(JAVA_LONG, NativeAbi.AsyncQuery.MAXIMUM_RUNTIME, milliseconds(query.maximumRuntime()));
    }

    private static long milliseconds(Duration duration) {
        try {
            return duration.toMillis();
        } catch (ArithmeticException exception) {
            throw new IllegalArgumentException("duration does not fit the native ABI", exception);
        }
    }
}

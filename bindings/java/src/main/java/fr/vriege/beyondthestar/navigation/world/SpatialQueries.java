package fr.vriege.beyondthestar.navigation.world;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.internal.motion.tracking.NativeTracking;
import fr.vriege.beyondthestar.internal.planning.tactical.NativeTactical;
import fr.vriege.beyondthestar.internal.query.NativeQueries;
import fr.vriege.beyondthestar.internal.world.spatial.NativeRaycasts;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.QuerySetup;
import fr.vriege.beyondthestar.navigation.tactical.TacticalConfig;
import fr.vriege.beyondthestar.navigation.tactical.TacticalResult;
import fr.vriege.beyondthestar.navigation.tactical.TacticalSetup;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryTracker;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryTrackingConfig;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryTrackingSetup;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeResource;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.function.BiFunction;
import java.util.function.Consumer;

/** Owned access to native Volume spatial queries, surviving source-handle closure.
 * A volume source remains live: serialize its edits with these queries. A captured provider
 * source keeps its immutable generation. Ground and Surface sources explicitly reject this service. */
@SuppressWarnings("exports")
public final class SpatialQueries extends NativeResource {
    /** Evaluates the query endpoints without searching for a route.
     * @param query segment endpoints and shared policy
     * @return native evaluation */
    public SegmentEvaluation evaluateSegment(PathQuery query) {
        return withBorrowedHandle(source -> NativeQueries.execute(nativeFunctions(), query, (request, arena) -> {
            var output = NativeStructures.structure(arena, NativeAbi.SegmentEvaluation.SIZE);
            nativeFunctions().spatial().spatialEvaluateSegment(source, request, output);
            return new SegmentEvaluation(
                    output.get(JAVA_INT, NativeAbi.SegmentEvaluation.VALID) != 0,
                    output.get(JAVA_FLOAT, NativeAbi.SegmentEvaluation.COST),
                    output.get(JAVA_FLOAT, NativeAbi.SegmentEvaluation.MINIMUM_CLEARANCE),
                    output.get(JAVA_LONG, NativeAbi.SegmentEvaluation.VALIDATION_SAMPLES));
        }));
    }
    /** Configures a geometric segment evaluation.
     * @param start segment origin
     * @param end segment destination
     * @param configure shared query builder
     * @return native evaluation */
    public SegmentEvaluation evaluateSegment(Vec3 start, Vec3 end, Consumer<QuerySetup> configure) {
        return evaluateSegment(PathQuery.between(start, end, configure));
    }
    /** Checks consecutive segments, without certifying source revisions, topology or actions.
     * @param path source geometry
     * @param query shared policy; its endpoints are ignored
     * @return native decision and work counter */
    public PathValidation validatePath(NavigationPath path, PathQuery query) {
        return withBorrowedHandle(source -> path.borrow(
                nativeFunctions(),
                route -> NativeQueries.execute(nativeFunctions(), query, (request, arena) -> {
                    var output = NativeStructures.structure(arena, NativeAbi.PathValidation.SIZE);
                    nativeFunctions().spatial().spatialValidatePath(source, route, request, output);
                    return new PathValidation(
                            output.get(JAVA_INT, NativeAbi.PathValidation.VALID) != 0,
                            output.get(JAVA_LONG, NativeAbi.PathValidation.VALIDATION_SAMPLES));
                })));
    }
    /** Configures validation of existing geometry.
     * @param path source geometry
     * @param configure shared query builder
     * @return native validation */
    public PathValidation validatePath(NavigationPath path, Consumer<QuerySetup> configure) {
        return validatePath(path, PathQuery.between(Vec3.ZERO, Vec3.ZERO, configure));
    }
    /** Copies and post-processes a single-Volume path; topology/actions are explicitly refused.
     * @param path unchanged input
     * @param query shared policy; endpoints ignored
     * @return independently owned result, to close explicitly */
    public NavigationPath processPath(NavigationPath path, PathQuery query) {
        return withBorrowedHandle(source -> path.borrow(
                nativeFunctions(),
                route -> NativeQueries.execute(
                        nativeFunctions(),
                        query,
                        (request, arena) -> NativeHandles.adopt(
                                nativeFunctions().spatial().spatialProcessPath(source, route, request, arena),
                                value -> new NavigationPath(nativeFunctions(), value),
                                nativeFunctions().path()::pathDestroy))));
    }
    /** Configures post-processing of existing geometry.
     * @param path unchanged input
     * @param configure shared query builder
     * @return owned processed path */
    public NavigationPath processPath(NavigationPath path, Consumer<QuerySetup> configure) {
        return processPath(path, PathQuery.between(Vec3.ZERO, Vec3.ZERO, configure));
    }

    /** Creates an owned tracker using this source generation.
     * @param config projection and target policy
     * @return native tracker */
    public TrajectoryTracker tracker(TrajectoryTrackingConfig config) {
        return NativeHandles.create(
                arena -> nativeFunctions()
                        .tracking()
                        .trackerCreate(handle(), NativeTracking.settings(arena, config), arena),
                value -> new TrajectoryTracker(nativeFunctions(), value),
                nativeFunctions().tracking()::trackerDestroy);
    }
    /** Creates a tracker with native defaults.
     * @return native tracker */
    public TrajectoryTracker tracker() {
        return tracker(TrajectoryTrackingConfig.defaults());
    }
    /** Creates a tracker with fluent configuration.
     * @param configure projection and target builder
     * @return native tracker */
    public TrajectoryTracker tracker(Consumer<TrajectoryTrackingSetup> configure) {
        return tracker(TrajectoryTrackingConfig.configure(configure));
    }

    /** Builds revision-bound native tactical data. Failures retain diagnostics in the result.
     * @param config construction limits
     * @return owned graph and outcome */
    public TacticalResult tactical(TacticalConfig config) {
        return NativeHandles.create(
                arena -> nativeFunctions()
                        .tactical()
                        .tacticalCreate(handle(), NativeTactical.settings(arena, config), arena),
                value -> new TacticalResult(nativeFunctions(), value),
                nativeFunctions().tactical()::tacticalDestroy);
    }
    /** Builds tactical data with native defaults.
     * @return owned graph and outcome */
    public TacticalResult tactical() {
        return tactical(TacticalConfig.defaults());
    }
    /** Configures and builds tactical data.
     * @param configure construction builder
     * @return owned graph and outcome */
    public TacticalResult tactical(Consumer<TacticalSetup> configure) {
        return tactical(TacticalConfig.configure(configure));
    }
    /** Finds complete-route length with the same policies and observation as an ordinary query.
     * Partial routes do not certify arrival.
     * @param query endpoints and complete query options
     * @return empty when no complete route succeeds */
    public Optional<Float> pathLength(PathQuery query) {
        return withBorrowedHandle(source -> NativeQueries.execute(nativeFunctions(), query, (request, arena) -> {
            var output = arena.allocate(NativeAbi.ReachabilityDistance.SIZE, JAVA_FLOAT.byteAlignment());
            nativeFunctions().spatial().spatialPathLength(source, request, output);
            return distance(output);
        }));
    }
    /** Configures a complete-route distance query.
     * @param start origin
     * @param goal destination
     * @param configure existing query builder
     * @return optional complete-route length */
    public Optional<Float> pathLength(Vec3 start, Vec3 goal, Consumer<QuerySetup> configure) {
        return pathLength(PathQuery.between(start, goal, configure));
    }
    /** Computes ordered complete-route distances, retaining misses.
     * @param query origin and shared policies; its goal is ignored
     * @param goals destinations
     * @return optional length per destination */
    public List<Optional<Float>> pathLengths(PathQuery query, List<Vec3> goals) {
        return withBorrowedHandle(source -> NativeQueries.execute(nativeFunctions(), query, (request, arena) -> {
            var output = arena.allocate(
                    (long) goals.size() * NativeAbi.ReachabilityDistance.SIZE, JAVA_FLOAT.byteAlignment());
            nativeFunctions()
                    .spatial()
                    .spatialPathLengths(
                            source, request, NativeGeometry.writeVec3List(arena, goals), goals.size(), output);
            var result = new ArrayList<Optional<Float>>(goals.size());
            for (int i = 0; i < goals.size(); ++i)
                result.add(distance(output.asSlice(
                        (long) i * NativeAbi.ReachabilityDistance.SIZE, NativeAbi.ReachabilityDistance.SIZE)));
            return List.copyOf(result);
        }));
    }
    /** Configures ordered distance queries.
     * @param origin shared origin
     * @param goals destinations
     * @param configure query builder
     * @return optional complete-route lengths */
    public List<Optional<Float>> pathLengths(Vec3 origin, List<Vec3> goals, Consumer<QuerySetup> configure) {
        return pathLengths(PathQuery.between(origin, origin, configure), goals);
    }
    /** Filters deterministic spatial candidates through actual complete-route queries.
     * At most {@code count} candidates are generated; rejected candidates are not replaced.
     * @param query origin and policies; its goal is ignored
     * @param region candidate bounds
     * @param count maximum candidate count
     * @param config shared spatial sampling settings
     * @return accepted candidates with their actual route lengths */
    public List<ReachablePoint> randomReachable(PathQuery query, Bounds3 region, int count, SpatialQueryConfig config) {
        if (count < 0) throw new IllegalArgumentException("negative sample count");
        return withSettings(
                config,
                (arena, settings) -> NativeQueries.execute(nativeFunctions(), query, (request, unused) -> {
                    var bounds = arena.allocate(NativeAbi.Size.AABB, JAVA_FLOAT.byteAlignment());
                    NativeGeometry.writeBounds(bounds, 0, region);
                    var output =
                            arena.allocate((long) count * NativeAbi.ReachablePoint.SIZE, JAVA_FLOAT.byteAlignment());
                    var actual = arena.allocate(JAVA_LONG);
                    nativeFunctions()
                            .spatial()
                            .spatialRandomReachable(handle(), request, bounds, count, settings, output, actual);
                    int size = Math.toIntExact(actual.get(JAVA_LONG, 0));
                    var result = new ArrayList<ReachablePoint>(size);
                    for (int i = 0; i < size; ++i) {
                        long offset = (long) i * NativeAbi.ReachablePoint.SIZE;
                        result.add(new ReachablePoint(
                                NativeGeometry.readVec3(output, offset + NativeAbi.ReachablePoint.POSITION),
                                output.get(JAVA_FLOAT, offset + NativeAbi.ReachablePoint.PATH_LENGTH)));
                    }
                    return List.copyOf(result);
                }));
    }
    /** Configures both existing policy builders without a terminal build call.
     * @param origin origin
     * @param region candidate bounds
     * @param count maximum candidate count
     * @param query query policy builder
     * @param sampling sampling builder
     * @return accepted candidates */
    public List<ReachablePoint> randomReachable(
            Vec3 origin, Bounds3 region, int count, Consumer<QuerySetup> query, Consumer<SpatialQuerySetup> sampling) {
        return randomReachable(
                PathQuery.between(origin, origin, query), region, count, SpatialQueryConfig.configure(sampling));
    }

    private static Optional<Float> distance(MemorySegment value) {
        return value.get(JAVA_INT, NativeAbi.ReachabilityDistance.FOUND) == 0
                ? Optional.empty()
                : Optional.of(value.get(JAVA_FLOAT, NativeAbi.ReachabilityDistance.LENGTH));
    }
    /** Infrastructure owner.
     * @param runtime library
     * @param handle owned service
     * @hidden */
    public SpatialQueries(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }

    /** Runs the native scalar raycaster.
     * @param query segment and traversal options
     * @return independently owned hit and traversal */
    public RaycastResult trace(RaycastQuery query) {
        return NativeHandles.create(
                arena -> nativeFunctions().spatial().spatialTrace(handle(), NativeRaycasts.query(arena, query), arena),
                value -> new RaycastResult(nativeFunctions(), value),
                nativeFunctions().spatial()::raycastDestroy);
    }
    /** Configures and runs a segment query.
     * @param start start position
     * @param end end position
     * @param configure synchronous setup
     * @return owned native result */
    public RaycastResult trace(Vec3 start, Vec3 end, Consumer<RaycastSetup> configure) {
        return trace(RaycastQuery.between(start, end, configure));
    }
    /** Traces this source followed by other sources, all in one coordinate frame.
     * Serialize source mutation/close with the operation. Uncovered gaps are not treated as solids.
     * @param additional other sources, preserving order and duplicates
     * @param query segment options
     * @return owned native multi-volume result */
    public RaycastResult traceAcross(List<SpatialQueries> additional, RaycastQuery query) {
        return NativeHandles.create(
                arena -> nativeFunctions()
                        .spatial()
                        .spatialTraceMany(
                                sourceArray(arena, additional),
                                (long) additional.size() + 1,
                                NativeRaycasts.query(arena, query),
                                arena),
                value -> new RaycastResult(nativeFunctions(), value),
                nativeFunctions().spatial()::raycastDestroy);
    }
    /** Enumerates native cone occupancy in this source.
     * @param query geometry and output quota
     * @return owned result */
    public ConeCastResult castCone(ConeCastQuery query) {
        return NativeHandles.create(
                arena -> nativeFunctions().spatial().spatialCone(handle(), NativeRaycasts.query(arena, query), arena),
                value -> new ConeCastResult(nativeFunctions(), value),
                nativeFunctions().spatial()::coneDestroy);
    }
    /** Configures native cone enumeration.
     * @param configure synchronous setup
     * @return owned result */
    public ConeCastResult castCone(Consumer<ConeCastSetup> configure) {
        return castCone(ConeCastQuery.configure(configure));
    }
    /** Enumerates this source and other sources in the same frame, with the native multi-volume quota rule.
     * @param additional other sources in enumeration order
     * @param query geometry and output quota
     * @return owned result */
    public ConeCastResult castConeAcross(List<SpatialQueries> additional, ConeCastQuery query) {
        return NativeHandles.create(
                arena -> nativeFunctions()
                        .spatial()
                        .spatialConeMany(
                                sourceArray(arena, additional),
                                (long) additional.size() + 1,
                                NativeRaycasts.query(arena, query),
                                arena),
                value -> new ConeCastResult(nativeFunctions(), value),
                nativeFunctions().spatial()::coneDestroy);
    }

    private MemorySegment sourceArray(Arena arena, List<SpatialQueries> additional) {
        var output = arena.allocate(ADDRESS, (long) additional.size() + 1);
        output.setAtIndex(ADDRESS, 0, handle());
        for (int i = 0; i < additional.size(); i++)
            output.setAtIndex(ADDRESS, (long) i + 1, handleOf(additional.get(i)));
        return output;
    }

    /** Tests native occupancy and clearance. Invalid radii return false, as in C++.
     * @param point volume position
     * @param radius clearance radius
     * @return whether the point is navigable */
    public boolean navigable(Vec3 point, float radius) {
        try (var arena = Arena.ofConfined()) {
            var output = arena.allocate(JAVA_INT);
            nativeFunctions()
                    .spatial()
                    .spatialNavigable(handle(), NativeGeometry.writeVec3List(arena, List.of(point)), radius, output);
            return output.get(JAVA_INT, 0) != 0;
        }
    }
    /** Tests zero-radius occupancy.
     * @param point volume position
     * @return whether the point is navigable */
    public boolean navigable(Vec3 point) {
        return navigable(point, 0);
    }

    /** Tests a batch in input order.
     * @param inputs volume positions
     * @param radius clearance radius
     * @return immutable native decisions */
    public List<Boolean> navigableBatch(List<Vec3> inputs, float radius) {
        try (var arena = Arena.ofConfined()) {
            var input = NativeGeometry.writeVec3List(arena, inputs);
            var output = arena.allocate(JAVA_INT, inputs.size());
            nativeFunctions().spatial().spatialNavigableBatch(handle(), input, inputs.size(), radius, output);
            var result = new ArrayList<Boolean>(inputs.size());
            for (int i = 0; i < inputs.size(); i++) result.add(output.getAtIndex(JAVA_INT, i) != 0);
            return List.copyOf(result);
        }
    }
    /** Tests a batch with zero clearance radius.
     * @param inputs positions
     * @return native decisions in input order */
    public List<Boolean> navigableBatch(List<Vec3> inputs) {
        return navigableBatch(inputs, 0);
    }
    /** Projects to the closest native navigable point within the configured limits.
     * @param point requested position
     * @param config work, clearance and scratch limits
     * @return projection, or empty when native limits yield no point */
    public Optional<SpatialProjection> project(Vec3 point, SpatialQueryConfig config) {
        return withSettings(config, (arena, settings) -> {
            var output = NativeStructures.structure(arena, NativeAbi.SpatialProjection.SIZE);
            try {
                nativeFunctions()
                        .spatial()
                        .spatialProject(
                                handle(), NativeGeometry.writeVec3List(arena, List.of(point)), settings, output);
            } catch (NativeException failure) {
                if (failure.status() == NativeStatus.NOT_READY) return Optional.empty();
                throw failure;
            }
            return projection(output);
        });
    }
    /** Projects with shared defaults.
     * @param point position
     * @return native projection */
    public Optional<SpatialProjection> project(Vec3 point) {
        return project(point, SpatialQueryConfig.defaults());
    }
    /** Configures and projects in one call.
     * @param point position
     * @param configure setup
     * @return native projection */
    public Optional<SpatialProjection> project(Vec3 point, Consumer<SpatialQuerySetup> configure) {
        return project(point, SpatialQueryConfig.configure(configure));
    }
    /** Projects a batch without dropping missing entries or changing input order.
     * @param inputs positions
     * @param config limits
     * @return optional result per input */
    public List<Optional<SpatialProjection>> projectBatch(List<Vec3> inputs, SpatialQueryConfig config) {
        return withSettings(config, (arena, settings) -> {
            var input = NativeGeometry.writeVec3List(arena, inputs);
            var output = arena.allocate((long) inputs.size() * NativeAbi.SpatialProjection.SIZE, 8);
            nativeFunctions().spatial().spatialProjectBatch(handle(), input, inputs.size(), settings, output);
            var result = new ArrayList<Optional<SpatialProjection>>(inputs.size());
            for (int i = 0; i < inputs.size(); i++)
                result.add(projection(
                        output.asSlice((long) i * NativeAbi.SpatialProjection.SIZE, NativeAbi.SpatialProjection.SIZE)));
            return List.copyOf(result);
        });
    }
    /** Projects a batch with shared defaults.
     * @param inputs positions
     * @return optional result per input */
    public List<Optional<SpatialProjection>> projectBatch(List<Vec3> inputs) {
        return projectBatch(inputs, SpatialQueryConfig.defaults());
    }
    /** Configures and projects a batch.
     * @param inputs positions
     * @param configure setup
     * @return optional result per input */
    public List<Optional<SpatialProjection>> projectBatch(List<Vec3> inputs, Consumer<SpatialQuerySetup> configure) {
        return projectBatch(inputs, SpatialQueryConfig.configure(configure));
    }
    /** Samples native navigable positions deterministically. A bounded search may return fewer points.
     * @param region volume-space bounds
     * @param count maximum output count
     * @param config clearance, seed and work limits
     * @return immutable positions */
    public List<Vec3> randomNavigable(Bounds3 region, int count, SpatialQueryConfig config) {
        if (count < 0) throw new IllegalArgumentException("negative sample count");
        return withSettings(config, (arena, settings) -> {
            var bounds = arena.allocate(NativeAbi.Size.AABB, JAVA_FLOAT.byteAlignment());
            NativeGeometry.writeBounds(bounds, 0, region);
            var output = arena.allocate((long) count * NativeAbi.Size.VEC3, JAVA_FLOAT.byteAlignment());
            var actual = arena.allocate(JAVA_LONG);
            nativeFunctions().spatial().spatialRandom(handle(), bounds, count, settings, output, actual);
            int size = Math.toIntExact(actual.get(JAVA_LONG, 0));
            return NativeGeometry.readVec3List(output, size);
        });
    }
    /** Samples using shared defaults.
     * @param region volume-space bounds
     * @param count maximum count
     * @return native positions */
    public List<Vec3> randomNavigable(Bounds3 region, int count) {
        return randomNavigable(region, count, SpatialQueryConfig.defaults());
    }
    /** Configures deterministic sampling.
     * @param region volume-space bounds
     * @param count maximum count
     * @param configure setup
     * @return native positions */
    public List<Vec3> randomNavigable(Bounds3 region, int count, Consumer<SpatialQuerySetup> configure) {
        return randomNavigable(region, count, SpatialQueryConfig.configure(configure));
    }

    private <T> T withSettings(SpatialQueryConfig config, BiFunction<Arena, MemorySegment, T> operation) {
        Objects.requireNonNull(config, "config");
        return withBorrowedHandle(unused -> {
            try (var arena = Arena.ofConfined()) {
                var settings = NativeStructures.structure(arena, NativeAbi.SpatialQuerySettings.SIZE);
                settings.set(JAVA_FLOAT, NativeAbi.SpatialQuerySettings.AGENT_RADIUS, config.agentRadius());
                settings.set(
                        JAVA_FLOAT,
                        NativeAbi.SpatialQuerySettings.MAXIMUM_PROJECTION_DISTANCE,
                        config.maximumProjectionDistance());
                settings.set(
                        JAVA_LONG,
                        NativeAbi.SpatialQuerySettings.MAXIMUM_VISITED_VOXELS,
                        config.maximumVisitedVoxels());
                settings.set(
                        JAVA_LONG, NativeAbi.SpatialQuerySettings.RANDOM_ATTEMPT_BUDGET, config.randomAttemptBudget());
                settings.set(JAVA_LONG, NativeAbi.SpatialQuerySettings.RANDOM_SEED, config.randomSeed());
                if (config.scratchBudget() == null) return operation.apply(arena, settings);
                return config.scratchBudget().borrow(nativeFunctions(), budget -> {
                    settings.set(ADDRESS, NativeAbi.SpatialQuerySettings.SCRATCH_BUDGET, budget);
                    return operation.apply(arena, settings);
                });
            }
        });
    }

    private static Optional<SpatialProjection> projection(MemorySegment data) {
        if (data.get(JAVA_INT, NativeAbi.SpatialProjection.FOUND) == 0) return Optional.empty();
        return Optional.of(new SpatialProjection(
                NativeGeometry.readVec3(data, NativeAbi.SpatialProjection.POSITION),
                NativeGeometry.readVoxelCoordinate(data, NativeAbi.SpatialProjection.VOXEL),
                data.get(JAVA_FLOAT, NativeAbi.SpatialProjection.DISTANCE)));
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().spatial().spatialDestroy(value);
    }
}

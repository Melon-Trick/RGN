package fr.vriege.beyondthestar.navigation.world;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.internal.NativeAbi;
import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativeMemory;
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
    /** Infrastructure owner.
     * @param runtime library
     * @param handle owned service
     * @hidden */
    public SpatialQueries(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }

    /** Tests native occupancy and clearance. Invalid radii return false, as in C++.
     * @param point volume position
     * @param radius clearance radius
     * @return whether the point is navigable */
    public boolean navigable(Vec3 point, float radius) {
        try (var arena = Arena.ofConfined()) {
            var output = arena.allocate(JAVA_INT);
            nativeFunctions().spatialNavigable(handle(), points(arena, List.of(point)), radius, output);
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
            var input = points(arena, inputs);
            var output = arena.allocate(JAVA_INT, inputs.size());
            nativeFunctions().spatialNavigableBatch(handle(), input, inputs.size(), radius, output);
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
            var output = NativeMemory.structure(arena, NativeAbi.SpatialProjection.SIZE);
            try {
                nativeFunctions().spatialProject(handle(), points(arena, List.of(point)), settings, output);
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
            var input = points(arena, inputs);
            var output = arena.allocate((long) inputs.size() * NativeAbi.SpatialProjection.SIZE, 8);
            nativeFunctions().spatialProjectBatch(handle(), input, inputs.size(), settings, output);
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
            NativeMemory.writeBounds(bounds, 0, region);
            var output = arena.allocate((long) count * NativeAbi.Size.VEC3, JAVA_FLOAT.byteAlignment());
            var actual = arena.allocate(JAVA_LONG);
            nativeFunctions().spatialRandom(handle(), bounds, count, settings, output, actual);
            int size = Math.toIntExact(actual.get(JAVA_LONG, 0));
            var result = new ArrayList<Vec3>(size);
            for (int i = 0; i < size; i++) result.add(NativeMemory.readVec3(output, (long) i * NativeAbi.Size.VEC3));
            return List.copyOf(result);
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
                var settings = NativeMemory.structure(arena, NativeAbi.SpatialQuerySettings.SIZE);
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

    private static MemorySegment points(Arena arena, List<Vec3> inputs) {
        var data = arena.allocate((long) inputs.size() * NativeAbi.Size.VEC3, JAVA_FLOAT.byteAlignment());
        for (int i = 0; i < inputs.size(); i++)
            NativeMemory.writeVec3(data, (long) i * NativeAbi.Size.VEC3, inputs.get(i));
        return data;
    }

    private static Optional<SpatialProjection> projection(MemorySegment data) {
        if (data.get(JAVA_INT, NativeAbi.SpatialProjection.FOUND) == 0) return Optional.empty();
        long voxel = NativeAbi.SpatialProjection.VOXEL;
        return Optional.of(new SpatialProjection(
                NativeMemory.readVec3(data, NativeAbi.SpatialProjection.POSITION),
                new VoxelCoordinate(
                        data.get(JAVA_INT, voxel),
                        data.get(JAVA_INT, voxel + JAVA_INT.byteSize()),
                        data.get(JAVA_INT, voxel + 2 * JAVA_INT.byteSize())),
                data.get(JAVA_FLOAT, NativeAbi.SpatialProjection.DISTANCE)));
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().spatialDestroy(value);
    }
}

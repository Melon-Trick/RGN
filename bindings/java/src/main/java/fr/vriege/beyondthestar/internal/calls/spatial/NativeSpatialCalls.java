package fr.vriege.beyondthestar.internal.calls.spatial;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofVoid;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.voidCall;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.runtime.NativeCallContext;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import java.lang.foreign.Arena;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed spatial ABI adapter; execution remains native. */
public final class NativeSpatialCalls {
    private final NativeCallContext context;
    private final MethodHandle volumeSpatialQueries;
    private final MethodHandle providerSpatialQueries;
    private final MethodHandle spatialDestroy;
    private final MethodHandle spatialNavigable;
    private final MethodHandle spatialNavigableBatch;
    private final MethodHandle spatialProject;
    private final MethodHandle spatialProjectBatch;
    private final MethodHandle spatialRandom;
    private final MethodHandle spatialTrace;
    private final MethodHandle spatialTraceMany;
    private final MethodHandle raycastDestroy;
    private final MethodHandle raycastInfo;
    private final MethodHandle raycastTraversal;
    private final MethodHandle spatialCone;
    private final MethodHandle spatialConeMany;
    private final MethodHandle coneDestroy;
    private final MethodHandle coneInfo;
    private final MethodHandle coneVoxels;
    private final MethodHandle spatialPathLength;
    private final MethodHandle spatialPathLengths;
    private final MethodHandle spatialRandomReachable;
    private final MethodHandle spatialEvaluateSegment;
    private final MethodHandle spatialValidatePath;
    private final MethodHandle spatialProcessPath;

    public NativeSpatialCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        volumeSpatialQueries = bind(linker, dispatch, NativeAbi.Api.VOLUME_SPATIAL_QUERIES, ofInt(ADDRESS, ADDRESS));
        providerSpatialQueries =
                bind(linker, dispatch, NativeAbi.Api.PROVIDER_SPATIAL_QUERIES, ofInt(ADDRESS, ADDRESS));
        spatialDestroy = bind(linker, dispatch, NativeAbi.Api.SPATIAL_DESTROY, ofVoid(ADDRESS));
        spatialNavigable =
                bind(linker, dispatch, NativeAbi.Api.SPATIAL_NAVIGABLE, ofInt(ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS));
        spatialNavigableBatch = bind(
                linker,
                dispatch,
                NativeAbi.Api.SPATIAL_NAVIGABLE_BATCH,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, JAVA_FLOAT, ADDRESS));
        spatialProject =
                bind(linker, dispatch, NativeAbi.Api.SPATIAL_PROJECT, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        spatialProjectBatch = bind(
                linker,
                dispatch,
                NativeAbi.Api.SPATIAL_PROJECT_BATCH,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        spatialRandom = bind(
                linker,
                dispatch,
                NativeAbi.Api.SPATIAL_RANDOM,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS));
        spatialTrace = bind(linker, dispatch, NativeAbi.Api.SPATIAL_TRACE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        spatialTraceMany =
                bind(linker, dispatch, NativeAbi.Api.SPATIAL_TRACE_MANY, ofInt(ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        raycastDestroy = bind(linker, dispatch, NativeAbi.Api.RAYCAST_DESTROY, ofVoid(ADDRESS));
        raycastInfo = bind(linker, dispatch, NativeAbi.Api.RAYCAST_INFO, ofInt(ADDRESS, ADDRESS));
        raycastTraversal = bind(
                linker,
                dispatch,
                NativeAbi.Api.RAYCAST_TRAVERSAL,
                ofInt(ADDRESS, JAVA_INT, JAVA_LONG, JAVA_LONG, ADDRESS));
        spatialCone = bind(linker, dispatch, NativeAbi.Api.SPATIAL_CONE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        spatialConeMany =
                bind(linker, dispatch, NativeAbi.Api.SPATIAL_CONE_MANY, ofInt(ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        coneDestroy = bind(linker, dispatch, NativeAbi.Api.CONE_DESTROY, ofVoid(ADDRESS));
        coneInfo = bind(linker, dispatch, NativeAbi.Api.CONE_INFO, ofInt(ADDRESS, ADDRESS));
        coneVoxels = bind(linker, dispatch, NativeAbi.Api.CONE_VOXELS, ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        spatialPathLength = bind(linker, dispatch, NativeAbi.Api.SPATIAL_PATH_LENGTH, ofInt(ADDRESS, ADDRESS, ADDRESS));
        spatialPathLengths = bind(
                linker,
                dispatch,
                NativeAbi.Api.SPATIAL_PATH_LENGTHS,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        spatialRandomReachable = bind(
                linker,
                dispatch,
                NativeAbi.Api.SPATIAL_RANDOM_REACHABLE,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS));
        spatialEvaluateSegment =
                bind(linker, dispatch, NativeAbi.Api.SPATIAL_EVALUATE_SEGMENT, ofInt(ADDRESS, ADDRESS, ADDRESS));
        spatialValidatePath =
                bind(linker, dispatch, NativeAbi.Api.SPATIAL_VALIDATE_PATH, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        spatialProcessPath =
                bind(linker, dispatch, NativeAbi.Api.SPATIAL_PROCESS_PATH, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
    }

    public MemorySegment volumeSpatialQueries(MemorySegment volume, Arena arena) {
        return this.context.outputHandle(volumeSpatialQueries, "volume_spatial_queries", arena, volume);
    }

    public MemorySegment providerSpatialQueries(MemorySegment provider, Arena arena) {
        return this.context.outputHandle(providerSpatialQueries, "provider_spatial_queries", arena, provider);
    }

    public void spatialDestroy(MemorySegment value) {
        voidCall(spatialDestroy, value);
    }

    public void spatialNavigable(MemorySegment value, MemorySegment point, float radius, MemorySegment output) {
        this.context.check(intCall(spatialNavigable, value, point, radius, output));
    }

    public void spatialNavigableBatch(
            MemorySegment value, MemorySegment points, long count, float radius, MemorySegment output) {
        this.context.check(intCall(spatialNavigableBatch, value, points, count, radius, output));
    }

    public void spatialProject(MemorySegment value, MemorySegment point, MemorySegment settings, MemorySegment output) {
        this.context.check(intCall(spatialProject, value, point, settings, output));
    }

    public void spatialProjectBatch(
            MemorySegment value, MemorySegment points, long count, MemorySegment settings, MemorySegment output) {
        this.context.check(intCall(spatialProjectBatch, value, points, count, settings, output));
    }

    public void spatialRandom(
            MemorySegment value,
            MemorySegment region,
            long requested_count,
            MemorySegment settings,
            MemorySegment output,
            MemorySegment count) {
        this.context.check(intCall(spatialRandom, value, region, requested_count, settings, output, count));
    }

    public MemorySegment spatialTrace(MemorySegment source, MemorySegment query, Arena arena) {
        return this.context.outputHandle(spatialTrace, "spatial_trace", arena, source, query);
    }

    public MemorySegment spatialTraceMany(MemorySegment sources, long count, MemorySegment query, Arena arena) {
        return this.context.outputHandle(spatialTraceMany, "spatial_trace_many", arena, sources, count, query);
    }

    public void raycastDestroy(MemorySegment result) {
        voidCall(raycastDestroy, result);
    }

    public void raycastInfo(MemorySegment result, MemorySegment output) {
        this.context.check(intCall(raycastInfo, result, output));
    }

    public void raycastTraversal(MemorySegment result, int hit_only, long first, long count, MemorySegment output) {
        this.context.check(intCall(raycastTraversal, result, hit_only, first, count, output));
    }

    public MemorySegment spatialCone(MemorySegment source, MemorySegment query, Arena arena) {
        return this.context.outputHandle(spatialCone, "spatial_cone", arena, source, query);
    }

    public MemorySegment spatialConeMany(MemorySegment sources, long count, MemorySegment query, Arena arena) {
        return this.context.outputHandle(spatialConeMany, "spatial_cone_many", arena, sources, count, query);
    }

    public void coneDestroy(MemorySegment result) {
        voidCall(coneDestroy, result);
    }

    public void coneInfo(MemorySegment result, MemorySegment output) {
        this.context.check(intCall(coneInfo, result, output));
    }

    public void coneVoxels(MemorySegment result, long first, long count, MemorySegment output) {
        this.context.check(intCall(coneVoxels, result, first, count, output));
    }

    public void spatialPathLength(MemorySegment source, MemorySegment query, MemorySegment output) {
        this.context.check(intCall(spatialPathLength, source, query, output));
    }

    public void spatialPathLengths(
            MemorySegment source, MemorySegment query, MemorySegment goals, long count, MemorySegment output) {
        this.context.check(intCall(spatialPathLengths, source, query, goals, count, output));
    }

    public void spatialRandomReachable(
            MemorySegment source,
            MemorySegment query,
            MemorySegment region,
            long requested_count,
            MemorySegment settings,
            MemorySegment output,
            MemorySegment count) {
        this.context.check(
                intCall(spatialRandomReachable, source, query, region, requested_count, settings, output, count));
    }

    public void spatialEvaluateSegment(MemorySegment source, MemorySegment query, MemorySegment output) {
        this.context.check(intCall(spatialEvaluateSegment, source, query, output));
    }

    public void spatialValidatePath(
            MemorySegment source, MemorySegment path, MemorySegment query, MemorySegment output) {
        this.context.check(intCall(spatialValidatePath, source, path, query, output));
    }

    public MemorySegment spatialProcessPath(
            MemorySegment source, MemorySegment path, MemorySegment query, Arena arena) {
        return this.context.outputHandle(spatialProcessPath, "spatial_process_path", arena, source, path, query);
    }
}

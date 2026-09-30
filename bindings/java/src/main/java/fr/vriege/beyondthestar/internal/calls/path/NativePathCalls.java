package fr.vriege.beyondthestar.internal.calls.path;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofVoid;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.voidCall;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.runtime.NativeCallContext;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import java.lang.foreign.Arena;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed path ABI adapter; execution remains native. */
public final class NativePathCalls {
    private final NativeCallContext context;
    private final MethodHandle pathSample;
    private final MethodHandle pathSamplesDestroy;
    private final MethodHandle pathSamplesCount;
    private final MethodHandle pathSamplesCopy;
    private final MethodHandle pathCreateData;
    private final MethodHandle pathCaptureData;
    private final MethodHandle pathDataDestroy;
    private final MethodHandle pathWriteResult;
    private final MethodHandle pathFind;
    private final MethodHandle pathDestroy;
    private final MethodHandle pathGetCount;
    private final MethodHandle pathGetPoint;
    private final MethodHandle pathGetInfo;
    private final MethodHandle pathGetCorridorCount;
    private final MethodHandle pathCaptureCorridor;
    private final MethodHandle corridorDestroy;
    private final MethodHandle corridorGetInfo;
    private final MethodHandle corridorCopyVertices;
    private final MethodHandle corridorCopyTriangles;
    private final MethodHandle corridorCopyCells;

    public NativePathCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        pathSample = bind(linker, dispatch, NativeAbi.Api.PATH_SAMPLE, ofInt(ADDRESS, JAVA_FLOAT, JAVA_LONG, ADDRESS));
        pathSamplesDestroy = bind(linker, dispatch, NativeAbi.Api.PATH_SAMPLES_DESTROY, ofVoid(ADDRESS));
        pathSamplesCount = bind(linker, dispatch, NativeAbi.Api.PATH_SAMPLES_COUNT, ofInt(ADDRESS, ADDRESS));
        pathSamplesCopy =
                bind(linker, dispatch, NativeAbi.Api.PATH_SAMPLES_COPY, ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        pathCreateData = bind(linker, dispatch, NativeAbi.Api.PATH_CREATE_DATA, ofInt(ADDRESS, ADDRESS));
        pathCaptureData = bind(linker, dispatch, NativeAbi.Api.PATH_CAPTURE_DATA, ofInt(ADDRESS, ADDRESS, ADDRESS));
        pathDataDestroy = bind(linker, dispatch, NativeAbi.Api.PATH_DATA_DESTROY, ofVoid(ADDRESS));
        pathWriteResult = bind(linker, dispatch, NativeAbi.Api.PATH_WRITE_RESULT, ofInt(ADDRESS, ADDRESS));
        pathFind = bind(linker, dispatch, NativeAbi.Api.PATH_FIND, ofInt(ADDRESS, ADDRESS, ADDRESS));
        pathDestroy = bind(linker, dispatch, NativeAbi.Api.PATH_DESTROY, ofVoid(ADDRESS));
        pathGetCount = bind(linker, dispatch, NativeAbi.Api.PATH_GET_COUNT, ofInt(ADDRESS, ADDRESS));
        pathGetPoint = bind(linker, dispatch, NativeAbi.Api.PATH_GET_POINT, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        pathGetInfo = bind(linker, dispatch, NativeAbi.Api.PATH_GET_INFO, ofInt(ADDRESS, ADDRESS));
        pathGetCorridorCount = bind(linker, dispatch, NativeAbi.Api.PATH_GET_CORRIDOR_COUNT, ofInt(ADDRESS, ADDRESS));
        pathCaptureCorridor =
                bind(linker, dispatch, NativeAbi.Api.PATH_CAPTURE_CORRIDOR, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        corridorDestroy = bind(linker, dispatch, NativeAbi.Api.CORRIDOR_DESTROY, ofVoid(ADDRESS));
        corridorGetInfo = bind(linker, dispatch, NativeAbi.Api.CORRIDOR_GET_INFO, ofInt(ADDRESS, ADDRESS));
        corridorCopyVertices = bind(
                linker, dispatch, NativeAbi.Api.CORRIDOR_COPY_VERTICES, ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        corridorCopyTriangles = bind(
                linker, dispatch, NativeAbi.Api.CORRIDOR_COPY_TRIANGLES, ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        corridorCopyCells = bind(
                linker, dispatch, NativeAbi.Api.CORRIDOR_COPY_CELLS, ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
    }

    public MemorySegment pathSample(MemorySegment path, float spacing, long maximum_samples, Arena arena) {
        return this.context.outputHandle(pathSample, "path_sample", arena, path, spacing, maximum_samples);
    }

    public void pathSamplesDestroy(MemorySegment samples) {
        voidCall(pathSamplesDestroy, samples);
    }

    public void pathSamplesCount(MemorySegment samples, MemorySegment count) {
        this.context.check(intCall(pathSamplesCount, samples, count));
    }

    public void pathSamplesCopy(MemorySegment samples, long first, long count, MemorySegment output) {
        this.context.check(intCall(pathSamplesCopy, samples, first, count, output));
    }

    public MemorySegment pathFind(MemorySegment volume, MemorySegment query, Arena arena) {
        return this.context.outputHandle(pathFind, "path", arena, volume, query);
    }

    public void pathDestroy(MemorySegment handle) {
        voidCall(pathDestroy, handle);
    }

    public long pathCount(MemorySegment path, Arena arena) {
        return this.context.readCount(pathGetCount, path, arena);
    }

    public void pathPoint(MemorySegment path, long index, MemorySegment output) {
        this.context.check(intCall(pathGetPoint, path, index, output));
    }

    public void pathInfo(MemorySegment path, MemorySegment output) {
        this.context.check(intCall(pathGetInfo, path, output));
    }

    public MemorySegment pathCreateData(MemorySegment data, Arena arena) {
        return this.context.outputHandle(pathCreateData, "complete path", arena, data);
    }

    public MemorySegment pathCaptureData(MemorySegment path, MemorySegment data, Arena arena) {
        return this.context.outputHandle(pathCaptureData, "path data", arena, path, data);
    }

    public void pathDataDestroy(MemorySegment owner) {
        voidCall(pathDataDestroy, owner);
    }

    public void pathWriteResult(MemorySegment path, MemorySegment request) {
        this.context.check(intCall(pathWriteResult, path, request));
    }

    public long pathCorridorCount(MemorySegment path, Arena arena) {
        return this.context.readCount(pathGetCorridorCount, path, arena);
    }

    public MemorySegment pathCaptureCorridor(MemorySegment path, long index, Arena arena) {
        return this.context.outputHandle(pathCaptureCorridor, "selected corridor", arena, path, index);
    }

    public void corridorDestroy(MemorySegment corridor) {
        voidCall(corridorDestroy, corridor);
    }

    public void corridorInfo(MemorySegment corridor, MemorySegment info) {
        this.context.check(intCall(corridorGetInfo, corridor, info));
    }

    public void corridorCopyVertices(MemorySegment corridor, long first, long count, MemorySegment output) {
        this.context.check(intCall(corridorCopyVertices, corridor, first, count, output));
    }

    public void corridorCopyTriangles(MemorySegment corridor, long first, long count, MemorySegment output) {
        this.context.check(intCall(corridorCopyTriangles, corridor, first, count, output));
    }

    public void corridorCopyCells(MemorySegment corridor, long first, long count, MemorySegment output) {
        this.context.check(intCall(corridorCopyCells, corridor, first, count, output));
    }
}

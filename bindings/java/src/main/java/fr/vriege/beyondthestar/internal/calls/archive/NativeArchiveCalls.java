package fr.vriege.beyondthestar.internal.calls.archive;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofVoid;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.voidCall;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.runtime.NativeCallContext;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import java.lang.foreign.Arena;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed archive ABI adapter; execution remains native. */
public final class NativeArchiveCalls {
    private final NativeCallContext context;
    private final MethodHandle chunkCreate;
    private final MethodHandle chunkDestroy;
    private final MethodHandle chunkLoadComplete;
    private final MethodHandle chunkRead;
    private final MethodHandle chunkWrite;
    private final MethodHandle chunkGetInfo;
    private final MethodHandle chunkGetVolume;
    private final MethodHandle chunkAddVolume;
    private final MethodHandle chunkClearVolumes;
    private final MethodHandle chunkSetBoundaries;
    private final MethodHandle chunkGetBoundary;
    private final MethodHandle chunkReplaceOccupied;
    private final MethodHandle worldArchiveCreate;
    private final MethodHandle worldArchiveDestroy;
    private final MethodHandle worldArchiveRead;
    private final MethodHandle worldArchiveWrite;
    private final MethodHandle worldArchiveAddChunk;
    private final MethodHandle worldArchivePrepare;
    private final MethodHandle worldArchiveAddDelta;
    private final MethodHandle worldArchiveApplyDeltas;
    private final MethodHandle worldArchiveInstall;
    private final MethodHandle worldArchiveClear;
    private final MethodHandle worldArchiveGetInfo;
    private final MethodHandle worldArchiveGetChunk;
    private final MethodHandle worldArchiveGetDelta;

    public NativeArchiveCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        chunkCreate = bind(linker, dispatch, NativeAbi.Api.CHUNK_CREATE, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        chunkDestroy = bind(linker, dispatch, NativeAbi.Api.CHUNK_DESTROY, ofVoid(ADDRESS));
        chunkLoadComplete = bind(linker, dispatch, NativeAbi.Api.CHUNK_LOAD_COMPLETE, ofInt(ADDRESS, ADDRESS));
        chunkRead = bind(linker, dispatch, NativeAbi.Api.CHUNK_READ, ofInt(ADDRESS, ADDRESS, ADDRESS));
        chunkWrite = bind(linker, dispatch, NativeAbi.Api.CHUNK_WRITE, ofInt(ADDRESS, ADDRESS));
        chunkGetInfo = bind(linker, dispatch, NativeAbi.Api.CHUNK_GET_INFO, ofInt(ADDRESS, ADDRESS));
        chunkGetVolume = bind(linker, dispatch, NativeAbi.Api.CHUNK_GET_VOLUME, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        chunkAddVolume = bind(linker, dispatch, NativeAbi.Api.CHUNK_ADD_VOLUME, ofInt(ADDRESS, ADDRESS));
        chunkClearVolumes = bind(linker, dispatch, NativeAbi.Api.CHUNK_CLEAR_VOLUMES, ofInt(ADDRESS));
        chunkSetBoundaries =
                bind(linker, dispatch, NativeAbi.Api.CHUNK_SET_BOUNDARIES, ofInt(ADDRESS, ADDRESS, JAVA_LONG));
        chunkGetBoundary = bind(
                linker,
                dispatch,
                NativeAbi.Api.CHUNK_GET_BOUNDARY,
                ofInt(ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, JAVA_LONG));
        chunkReplaceOccupied = bind(
                linker,
                dispatch,
                NativeAbi.Api.CHUNK_REPLACE_OCCUPIED,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        worldArchiveCreate = bind(linker, dispatch, NativeAbi.Api.WORLD_ARCHIVE_CREATE, ofInt(ADDRESS));
        worldArchiveDestroy = bind(linker, dispatch, NativeAbi.Api.WORLD_ARCHIVE_DESTROY, ofVoid(ADDRESS));
        worldArchiveRead = bind(linker, dispatch, NativeAbi.Api.WORLD_ARCHIVE_READ, ofInt(ADDRESS, ADDRESS, ADDRESS));
        worldArchiveWrite = bind(linker, dispatch, NativeAbi.Api.WORLD_ARCHIVE_WRITE, ofInt(ADDRESS, ADDRESS));
        worldArchiveAddChunk = bind(linker, dispatch, NativeAbi.Api.WORLD_ARCHIVE_ADD_CHUNK, ofInt(ADDRESS, ADDRESS));
        worldArchivePrepare = bind(
                linker,
                dispatch,
                NativeAbi.Api.WORLD_ARCHIVE_PREPARE,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, JAVA_INT, ADDRESS));
        worldArchiveAddDelta = bind(linker, dispatch, NativeAbi.Api.WORLD_ARCHIVE_ADD_DELTA, ofInt(ADDRESS, ADDRESS));
        worldArchiveApplyDeltas =
                bind(linker, dispatch, NativeAbi.Api.WORLD_ARCHIVE_APPLY_DELTAS, ofInt(ADDRESS, ADDRESS));
        worldArchiveInstall = bind(linker, dispatch, NativeAbi.Api.WORLD_ARCHIVE_INSTALL, ofInt(ADDRESS, ADDRESS));
        worldArchiveClear = bind(linker, dispatch, NativeAbi.Api.WORLD_ARCHIVE_CLEAR, ofInt(ADDRESS));
        worldArchiveGetInfo = bind(linker, dispatch, NativeAbi.Api.WORLD_ARCHIVE_GET_INFO, ofInt(ADDRESS, ADDRESS));
        worldArchiveGetChunk =
                bind(linker, dispatch, NativeAbi.Api.WORLD_ARCHIVE_GET_CHUNK, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        worldArchiveGetDelta = bind(
                linker,
                dispatch,
                NativeAbi.Api.WORLD_ARCHIVE_GET_DELTA,
                ofInt(ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, JAVA_LONG));
    }

    public MemorySegment chunkRead(MemorySegment a0, MemorySegment a1, Arena arena) {
        return this.context.outputHandle(chunkRead, "archive resource", arena, a0, a1);
    }

    public void chunkWrite(MemorySegment a0, MemorySegment a1) {
        this.context.check(intCall(chunkWrite, a0, a1));
    }

    public void chunkGetInfo(MemorySegment a0, MemorySegment a1) {
        this.context.check(intCall(chunkGetInfo, a0, a1));
    }

    public MemorySegment chunkGetVolume(MemorySegment a0, long a1, Arena arena) {
        return this.context.outputHandle(chunkGetVolume, "archive resource", arena, a0, a1);
    }

    public void chunkAddVolume(MemorySegment a0, MemorySegment a1) {
        this.context.check(intCall(chunkAddVolume, a0, a1));
    }

    public void chunkClearVolumes(MemorySegment a0) {
        this.context.check(intCall(chunkClearVolumes, a0));
    }

    public void chunkSetBoundaries(MemorySegment a0, MemorySegment a1, long a2) {
        this.context.check(intCall(chunkSetBoundaries, a0, a1, a2));
    }

    public void chunkGetBoundary(MemorySegment a0, long a1, MemorySegment a2, MemorySegment a3, long a4) {
        this.context.check(intCall(chunkGetBoundary, a0, a1, a2, a3, a4));
    }

    public void chunkReplaceOccupied(MemorySegment a0, MemorySegment a1, MemorySegment a2, long a3, MemorySegment a4) {
        this.context.check(intCall(chunkReplaceOccupied, a0, a1, a2, a3, a4));
    }

    public MemorySegment worldArchiveCreate(Arena arena) {
        return this.context.outputHandle(worldArchiveCreate, "archive resource", arena);
    }

    public void worldArchiveDestroy(MemorySegment a0) {
        voidCall(worldArchiveDestroy, a0);
    }

    public MemorySegment worldArchiveRead(MemorySegment a0, MemorySegment a1, Arena arena) {
        return this.context.outputHandle(worldArchiveRead, "archive resource", arena, a0, a1);
    }

    public void worldArchiveWrite(MemorySegment a0, MemorySegment a1) {
        this.context.check(intCall(worldArchiveWrite, a0, a1));
    }

    public void worldArchiveAddChunk(MemorySegment a0, MemorySegment a1) {
        this.context.check(intCall(worldArchiveAddChunk, a0, a1));
    }

    public void worldArchivePrepare(
            MemorySegment a0, MemorySegment a1, long a2, MemorySegment a3, int a4, MemorySegment a5) {
        this.context.check(intCall(worldArchivePrepare, a0, a1, a2, a3, a4, a5));
    }

    public void worldArchiveAddDelta(MemorySegment a0, MemorySegment a1) {
        this.context.check(intCall(worldArchiveAddDelta, a0, a1));
    }

    public void worldArchiveApplyDeltas(MemorySegment a0, MemorySegment a1) {
        this.context.check(intCall(worldArchiveApplyDeltas, a0, a1));
    }

    public void worldArchiveInstall(MemorySegment a0, MemorySegment a1) {
        this.context.check(intCall(worldArchiveInstall, a0, a1));
    }

    public void worldArchiveClear(MemorySegment a0) {
        this.context.check(intCall(worldArchiveClear, a0));
    }

    public void worldArchiveGetInfo(MemorySegment a0, MemorySegment a1) {
        this.context.check(intCall(worldArchiveGetInfo, a0, a1));
    }

    public void worldArchiveGetChunk(MemorySegment a0, long a1, MemorySegment a2) {
        this.context.check(intCall(worldArchiveGetChunk, a0, a1, a2));
    }

    public void worldArchiveGetDelta(MemorySegment a0, long a1, MemorySegment a2, MemorySegment a3, long a4) {
        this.context.check(intCall(worldArchiveGetDelta, a0, a1, a2, a3, a4));
    }

    public MemorySegment chunkCreate(MemorySegment volumes, long count, Arena arena) {
        return this.context.outputHandle(chunkCreate, "chunk", arena, volumes, count);
    }

    public void chunkDestroy(MemorySegment chunk) {
        voidCall(chunkDestroy, chunk);
    }

    public void chunkLoadComplete(MemorySegment request, MemorySegment chunk) {
        this.context.check(intCall(chunkLoadComplete, request, chunk));
    }
}

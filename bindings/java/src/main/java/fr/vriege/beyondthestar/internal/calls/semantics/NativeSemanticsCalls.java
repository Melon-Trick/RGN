package fr.vriege.beyondthestar.internal.calls.semantics;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofVoid;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.voidCall;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.runtime.NativeCallContext;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import java.lang.foreign.Arena;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed semantics ABI adapter; execution remains native. */
public final class NativeSemanticsCalls {
    private final NativeCallContext context;
    private final MethodHandle semanticCreate;
    private final MethodHandle semanticDestroy;
    private final MethodHandle semanticPut;
    private final MethodHandle semanticRemove;
    private final MethodHandle semanticClear;
    private final MethodHandle semanticRevision;
    private final MethodHandle semanticSnapshot;
    private final MethodHandle semanticSnapshotDestroy;
    private final MethodHandle semanticSnapshotInfo;
    private final MethodHandle semanticSnapshotArea;
    private final MethodHandle semanticSnapshotFind;
    private final MethodHandle semanticSnapshotResolve;
    private final MethodHandle semanticSnapshotAnnotate;
    private final MethodHandle semanticSnapshotPolicy;

    public NativeSemanticsCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        semanticCreate = bind(linker, dispatch, NativeAbi.Api.SEMANTIC_CREATE, ofInt(ADDRESS));
        semanticDestroy = bind(linker, dispatch, NativeAbi.Api.SEMANTIC_DESTROY, ofVoid(ADDRESS));
        semanticPut = bind(linker, dispatch, NativeAbi.Api.SEMANTIC_PUT, ofInt(ADDRESS, ADDRESS, ADDRESS));
        semanticRemove = bind(linker, dispatch, NativeAbi.Api.SEMANTIC_REMOVE, ofInt(ADDRESS, JAVA_LONG));
        semanticClear = bind(linker, dispatch, NativeAbi.Api.SEMANTIC_CLEAR, ofInt(ADDRESS));
        semanticRevision = bind(linker, dispatch, NativeAbi.Api.SEMANTIC_REVISION, ofInt(ADDRESS, ADDRESS));
        semanticSnapshot = bind(linker, dispatch, NativeAbi.Api.SEMANTIC_SNAPSHOT, ofInt(ADDRESS, ADDRESS));
        semanticSnapshotDestroy = bind(linker, dispatch, NativeAbi.Api.SEMANTIC_SNAPSHOT_DESTROY, ofVoid(ADDRESS));
        semanticSnapshotInfo =
                bind(linker, dispatch, NativeAbi.Api.SEMANTIC_SNAPSHOT_INFO, ofInt(ADDRESS, ADDRESS, ADDRESS));
        semanticSnapshotArea =
                bind(linker, dispatch, NativeAbi.Api.SEMANTIC_SNAPSHOT_AREA, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        semanticSnapshotFind =
                bind(linker, dispatch, NativeAbi.Api.SEMANTIC_SNAPSHOT_FIND, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        semanticSnapshotResolve =
                bind(linker, dispatch, NativeAbi.Api.SEMANTIC_SNAPSHOT_RESOLVE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        semanticSnapshotAnnotate = bind(
                linker,
                dispatch,
                NativeAbi.Api.SEMANTIC_SNAPSHOT_ANNOTATE,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        semanticSnapshotPolicy =
                bind(linker, dispatch, NativeAbi.Api.SEMANTIC_SNAPSHOT_POLICY, ofInt(ADDRESS, ADDRESS, ADDRESS));
    }

    public MemorySegment semanticCreate(Arena arena) {
        return this.context.outputHandle(semanticCreate, "semantic_create", arena);
    }

    public void semanticDestroy(MemorySegment value) {
        voidCall(semanticDestroy, value);
    }

    public void semanticPut(MemorySegment value, MemorySegment area, MemorySegment output) {
        this.context.check(intCall(semanticPut, value, area, output));
    }

    public void semanticRemove(MemorySegment value, long id) {
        this.context.check(intCall(semanticRemove, value, id));
    }

    public void semanticClear(MemorySegment value) {
        this.context.check(intCall(semanticClear, value));
    }

    public void semanticRevision(MemorySegment value, MemorySegment output) {
        this.context.check(intCall(semanticRevision, value, output));
    }

    public MemorySegment semanticSnapshot(MemorySegment value, Arena arena) {
        return this.context.outputHandle(semanticSnapshot, "semantic_snapshot", arena, value);
    }

    public void semanticSnapshotDestroy(MemorySegment value) {
        voidCall(semanticSnapshotDestroy, value);
    }

    public void semanticSnapshotInfo(MemorySegment value, MemorySegment revision, MemorySegment count) {
        this.context.check(intCall(semanticSnapshotInfo, value, revision, count));
    }

    public void semanticSnapshotArea(MemorySegment value, long index, MemorySegment output) {
        this.context.check(intCall(semanticSnapshotArea, value, index, output));
    }

    public void semanticSnapshotFind(MemorySegment value, long id, MemorySegment output) {
        this.context.check(intCall(semanticSnapshotFind, value, id, output));
    }

    public void semanticSnapshotResolve(MemorySegment value, MemorySegment point, MemorySegment output) {
        this.context.check(intCall(semanticSnapshotResolve, value, point, output));
    }

    public void semanticSnapshotAnnotate(
            MemorySegment value, MemorySegment path, MemorySegment output, long capacity, MemorySegment count) {
        this.context.check(intCall(semanticSnapshotAnnotate, value, path, output, capacity, count));
    }

    public MemorySegment semanticSnapshotPolicy(MemorySegment value, MemorySegment settings, Arena arena) {
        return this.context.outputHandle(semanticSnapshotPolicy, "semantic_snapshot_policy", arena, value, settings);
    }
}

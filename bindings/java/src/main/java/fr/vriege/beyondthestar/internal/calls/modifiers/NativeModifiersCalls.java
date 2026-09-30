package fr.vriege.beyondthestar.internal.calls.modifiers;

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

/** Typed modifiers ABI adapter; execution remains native. */
public final class NativeModifiersCalls {
    private final NativeCallContext context;
    private final MethodHandle occlusionCreate;
    private final MethodHandle occlusionDestroy;
    private final MethodHandle occlusionUpdate;
    private final MethodHandle occlusionUpdateShape;
    private final MethodHandle occlusionClear;
    private final MethodHandle occlusionInfo;
    private final MethodHandle occlusionCopyVoxels;
    private final MethodHandle modifiersCreate;
    private final MethodHandle modifiersDestroy;
    private final MethodHandle modifiersAdd;
    private final MethodHandle modifiersUpdate;
    private final MethodHandle modifiersRemove;
    private final MethodHandle modifiersClear;
    private final MethodHandle modifiersRevision;
    private final MethodHandle modifiersPathAffected;
    private final MethodHandle modifiersSnapshot;
    private final MethodHandle modifierSnapshotDestroy;
    private final MethodHandle modifierSnapshotInfo;
    private final MethodHandle modifierSnapshotVolume;
    private final MethodHandle modifierSnapshotSample;
    private final MethodHandle modifierSnapshotPolicy;

    public NativeModifiersCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        occlusionCreate = bind(linker, dispatch, NativeAbi.Api.OCCLUSION_CREATE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        occlusionDestroy = bind(linker, dispatch, NativeAbi.Api.OCCLUSION_DESTROY, ofVoid(ADDRESS));
        occlusionUpdate = bind(linker, dispatch, NativeAbi.Api.OCCLUSION_UPDATE, ofInt(ADDRESS, ADDRESS, JAVA_LONG));
        occlusionUpdateShape = bind(
                linker, dispatch, NativeAbi.Api.OCCLUSION_UPDATE_SHAPE, ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG));
        occlusionClear = bind(linker, dispatch, NativeAbi.Api.OCCLUSION_CLEAR, ofInt(ADDRESS));
        occlusionInfo = bind(linker, dispatch, NativeAbi.Api.OCCLUSION_INFO, ofInt(ADDRESS, ADDRESS));
        occlusionCopyVoxels = bind(
                linker, dispatch, NativeAbi.Api.OCCLUSION_COPY_VOXELS, ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        modifiersCreate = bind(linker, dispatch, NativeAbi.Api.MODIFIERS_CREATE, ofInt(JAVA_LONG, ADDRESS));
        modifiersDestroy = bind(linker, dispatch, NativeAbi.Api.MODIFIERS_DESTROY, ofVoid(ADDRESS));
        modifiersAdd = bind(linker, dispatch, NativeAbi.Api.MODIFIERS_ADD, ofInt(ADDRESS, ADDRESS, ADDRESS));
        modifiersUpdate = bind(linker, dispatch, NativeAbi.Api.MODIFIERS_UPDATE, ofInt(ADDRESS, ADDRESS));
        modifiersRemove = bind(linker, dispatch, NativeAbi.Api.MODIFIERS_REMOVE, ofInt(ADDRESS, JAVA_LONG));
        modifiersClear = bind(linker, dispatch, NativeAbi.Api.MODIFIERS_CLEAR, ofInt(ADDRESS));
        modifiersRevision = bind(linker, dispatch, NativeAbi.Api.MODIFIERS_REVISION, ofInt(ADDRESS, ADDRESS));
        modifiersPathAffected = bind(
                linker, dispatch, NativeAbi.Api.MODIFIERS_PATH_AFFECTED, ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        modifiersSnapshot = bind(linker, dispatch, NativeAbi.Api.MODIFIERS_SNAPSHOT, ofInt(ADDRESS, ADDRESS));
        modifierSnapshotDestroy = bind(linker, dispatch, NativeAbi.Api.MODIFIER_SNAPSHOT_DESTROY, ofVoid(ADDRESS));
        modifierSnapshotInfo = bind(linker, dispatch, NativeAbi.Api.MODIFIER_SNAPSHOT_INFO, ofInt(ADDRESS, ADDRESS));
        modifierSnapshotVolume =
                bind(linker, dispatch, NativeAbi.Api.MODIFIER_SNAPSHOT_VOLUME, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        modifierSnapshotSample = bind(
                linker, dispatch, NativeAbi.Api.MODIFIER_SNAPSHOT_SAMPLE, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        modifierSnapshotPolicy =
                bind(linker, dispatch, NativeAbi.Api.MODIFIER_SNAPSHOT_POLICY, ofInt(ADDRESS, ADDRESS, ADDRESS));
    }

    public MemorySegment occlusionCreate(MemorySegment volume, MemorySegment budget, Arena arena) {
        return this.context.outputHandle(occlusionCreate, "occlusion_create", arena, volume, budget);
    }

    public void occlusionDestroy(MemorySegment value) {
        voidCall(occlusionDestroy, value);
    }

    public void occlusionUpdate(MemorySegment value, MemorySegment voxels, long count) {
        this.context.check(intCall(occlusionUpdate, value, voxels, count));
    }

    public void occlusionUpdateShape(
            MemorySegment value, MemorySegment shape, MemorySegment transform, long maximumVoxelTests) {
        this.context.check(intCall(occlusionUpdateShape, value, shape, transform, maximumVoxelTests));
    }

    public void occlusionClear(MemorySegment value) {
        this.context.check(intCall(occlusionClear, value));
    }

    public void occlusionInfo(MemorySegment value, MemorySegment output) {
        this.context.check(intCall(occlusionInfo, value, output));
    }

    public void occlusionCopyVoxels(MemorySegment value, MemorySegment output, long capacity, MemorySegment count) {
        this.context.check(intCall(occlusionCopyVoxels, value, output, capacity, count));
    }

    public MemorySegment modifiersCreate(long maximumHistory, Arena arena) {
        return this.context.outputHandle(modifiersCreate, "modifiers_create", arena, maximumHistory);
    }

    public void modifiersDestroy(MemorySegment value) {
        voidCall(modifiersDestroy, value);
    }

    public void modifiersAdd(MemorySegment value, MemorySegment modifier, MemorySegment output) {
        this.context.check(intCall(modifiersAdd, value, modifier, output));
    }

    public void modifiersUpdate(MemorySegment value, MemorySegment modifier) {
        this.context.check(intCall(modifiersUpdate, value, modifier));
    }

    public void modifiersRemove(MemorySegment value, long id) {
        this.context.check(intCall(modifiersRemove, value, id));
    }

    public void modifiersClear(MemorySegment value) {
        this.context.check(intCall(modifiersClear, value));
    }

    public void modifiersRevision(MemorySegment value, MemorySegment output) {
        this.context.check(intCall(modifiersRevision, value, output));
    }

    public void modifiersPathAffected(
            MemorySegment value, MemorySegment path, long sinceRevision, MemorySegment output) {
        this.context.check(intCall(modifiersPathAffected, value, path, sinceRevision, output));
    }

    public MemorySegment modifiersSnapshot(MemorySegment value, Arena arena) {
        return this.context.outputHandle(modifiersSnapshot, "modifiers_snapshot", arena, value);
    }

    public void modifierSnapshotDestroy(MemorySegment value) {
        voidCall(modifierSnapshotDestroy, value);
    }

    public void modifierSnapshotInfo(MemorySegment value, MemorySegment output) {
        this.context.check(intCall(modifierSnapshotInfo, value, output));
    }

    public void modifierSnapshotVolume(MemorySegment value, long index, MemorySegment output) {
        this.context.check(intCall(modifierSnapshotVolume, value, index, output));
    }

    public void modifierSnapshotSample(
            MemorySegment value, MemorySegment point, MemorySegment usage, MemorySegment cost) {
        this.context.check(intCall(modifierSnapshotSample, value, point, usage, cost));
    }

    public MemorySegment modifierSnapshotPolicy(MemorySegment value, MemorySegment policy, Arena arena) {
        return this.context.outputHandle(modifierSnapshotPolicy, "modifier_snapshot_policy", arena, value, policy);
    }
}

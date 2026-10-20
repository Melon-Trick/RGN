package fr.vriege.rgn.internal.calls.constraints;

import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.ofInt;
import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.ofVoid;
import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.voidCall;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;

import fr.vriege.rgn.internal.calls.runtime.NativeCallContext;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import java.lang.foreign.Arena;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed constraints ABI adapter; execution remains native. */
public final class NativeConstraintsCalls {
    private final NativeCallContext context;
    private final MethodHandle constraintCreate;
    private final MethodHandle constraintRetain;
    private final MethodHandle constraintCallbacks;
    private final MethodHandle constraintDestroy;
    private final MethodHandle constraintStamp;
    private final MethodHandle constraintContains;
    private final MethodHandle constraintPermitsSegment;
    private final MethodHandle constraintPreferredRoom;
    private final MethodHandle constraintClassifySegment;

    public NativeConstraintsCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        constraintCreate = bind(linker, dispatch, NativeAbi.Api.CONSTRAINT_CREATE, ofInt(ADDRESS, ADDRESS));
        constraintRetain = bind(linker, dispatch, NativeAbi.Api.CONSTRAINT_RETAIN, ofInt(ADDRESS, ADDRESS));
        constraintCallbacks = bind(linker, dispatch, NativeAbi.Api.CONSTRAINT_CALLBACKS, ofInt(ADDRESS, ADDRESS));
        constraintDestroy = bind(linker, dispatch, NativeAbi.Api.CONSTRAINT_DESTROY, ofVoid(ADDRESS));
        constraintStamp = bind(linker, dispatch, NativeAbi.Api.CONSTRAINT_STAMP, ofInt(ADDRESS, ADDRESS));
        constraintContains =
                bind(linker, dispatch, NativeAbi.Api.CONSTRAINT_CONTAINS, ofInt(ADDRESS, ADDRESS, ADDRESS));
        constraintPermitsSegment = bind(
                linker,
                dispatch,
                NativeAbi.Api.CONSTRAINT_PERMITS_SEGMENT,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS));
        constraintClassifySegment = bind(
                linker,
                dispatch,
                NativeAbi.Api.CONSTRAINT_CLASSIFY_SEGMENT,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS));
        constraintPreferredRoom = bind(
                linker,
                dispatch,
                NativeAbi.Api.CONSTRAINT_PREFERRED_ROOM,
                ofInt(ADDRESS, ADDRESS, JAVA_FLOAT, JAVA_FLOAT, ADDRESS));
    }

    public MemorySegment constraintCreate(MemorySegment settings, Arena arena) {
        return this.context.outputHandle(constraintCreate, "constraint_create", arena, settings);
    }

    public MemorySegment constraintRetain(MemorySegment source, Arena arena) {
        return this.context.outputHandle(constraintRetain, "constraint_retain", arena, source);
    }

    public void constraintCallbacks(MemorySegment owner, MemorySegment output) {
        this.context.check(intCall(constraintCallbacks, owner, output));
    }

    public void constraintDestroy(MemorySegment value) {
        voidCall(constraintDestroy, value);
    }

    public void constraintStamp(MemorySegment value, MemorySegment output) {
        this.context.check(intCall(constraintStamp, value, output));
    }

    public void constraintContains(MemorySegment value, MemorySegment point, MemorySegment output) {
        this.context.check(intCall(constraintContains, value, point, output));
    }

    public void constraintPermitsSegment(
            MemorySegment value, MemorySegment start, MemorySegment end, float radius, MemorySegment output) {
        this.context.check(intCall(constraintPermitsSegment, value, start, end, radius, output));
    }

    public void constraintClassifySegment(
            MemorySegment value, MemorySegment start, MemorySegment end, float radius, MemorySegment output) {
        this.context.check(intCall(constraintClassifySegment, value, start, end, radius, output));
    }

    public void constraintPreferredRoom(
            MemorySegment value, MemorySegment point, float radius, float horizon, MemorySegment output) {
        this.context.check(intCall(constraintPreferredRoom, value, point, radius, horizon, output));
    }
}

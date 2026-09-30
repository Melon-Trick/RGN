package fr.vriege.beyondthestar.internal.calls.inspection;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.voidCall;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.runtime.NativeCallContext;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed inspection ABI adapter; execution remains native. */
public final class NativeInspectionCalls {
    private final NativeCallContext context;
    private final MethodHandle inspectionCreate;
    private final MethodHandle volumeInspect;
    private final MethodHandle groundInspect;
    private final MethodHandle inspectionDestroy;
    private final MethodHandle inspectionGetInfo;
    private final MethodHandle inspectionGetPrimitive;

    public NativeInspectionCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        inspectionCreate =
                bind(linker, dispatch, NativeAbi.Api.INSPECTION_CREATE, ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        volumeInspect = bind(linker, dispatch, NativeAbi.Api.VOLUME_INSPECT, ofInt(ADDRESS, ADDRESS, ADDRESS));
        groundInspect = bind(linker, dispatch, NativeAbi.Api.GROUND_INSPECT, ofInt(ADDRESS, ADDRESS, ADDRESS));
        inspectionDestroy =
                bind(linker, dispatch, NativeAbi.Api.INSPECTION_DESTROY, FunctionDescriptor.ofVoid(ADDRESS));
        inspectionGetInfo = bind(linker, dispatch, NativeAbi.Api.INSPECTION_GET_INFO, ofInt(ADDRESS, ADDRESS));
        inspectionGetPrimitive =
                bind(linker, dispatch, NativeAbi.Api.INSPECTION_GET_PRIMITIVE, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
    }

    public MemorySegment inspectionCreate(MemorySegment info, MemorySegment primitives, long count, Arena arena) {
        return this.context.outputHandle(inspectionCreate, "inspection_create", arena, info, primitives, count);
    }

    public MemorySegment volumeInspect(MemorySegment volume, MemorySegment settings, Arena arena) {
        return this.context.outputHandle(volumeInspect, "volume inspection", arena, volume, settings);
    }

    public MemorySegment groundInspect(MemorySegment ground, MemorySegment settings, Arena arena) {
        return this.context.outputHandle(groundInspect, "ground inspection", arena, ground, settings);
    }

    public void inspectionDestroy(MemorySegment snapshot) {
        voidCall(inspectionDestroy, snapshot);
    }

    public void inspectionInfo(MemorySegment snapshot, MemorySegment output) {
        this.context.check(intCall(inspectionGetInfo, snapshot, output));
    }

    public void inspectionPrimitive(MemorySegment snapshot, long index, MemorySegment output) {
        this.context.check(intCall(inspectionGetPrimitive, snapshot, index, output));
    }
}

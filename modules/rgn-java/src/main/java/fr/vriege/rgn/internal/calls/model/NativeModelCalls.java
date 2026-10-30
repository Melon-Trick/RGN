package fr.vriege.rgn.internal.calls.model;

import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.ofInt;
import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.ofVoid;
import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.voidCall;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.internal.calls.runtime.NativeCallContext;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.framework.ownership.NativeCallbackOwner;
import java.lang.foreign.Arena;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed model ABI adapter; execution remains native. */
public final class NativeModelCalls {
    private final NativeCallContext context;
    private final MethodHandle motionModelCopyName;
    private final MethodHandle motionModelGroundVehicle;
    private final MethodHandle motionModelSixDof;
    private final MethodHandle motionModelCustom;
    private final MethodHandle motionModelDestroy;
    private final MethodHandle motionModelStep;
    private final MethodHandle drivenStep;
    private final MethodHandle drivenStepWithReceipt;
    private final MethodHandle drivenSchedule;
    private final MethodHandle drivenReservedStep;
    private final MethodHandle drivenReservedStepWithReceipt;
    private final MethodHandle drivenRecover;
    private final MethodHandle motionModelDrive;
    private final MethodHandle motionModelRegistryCreate;
    private final MethodHandle motionModelRegistryDestroy;
    private final MethodHandle motionModelRegistryRegister;
    private final MethodHandle motionModelRegistryUnregister;
    private final MethodHandle motionModelRegistryResolve;
    private final MethodHandle motionModelRegistryCopyIds;
    private final MethodHandle motionModelRegistryClear;

    public NativeModelCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        drivenReservedStepWithReceipt = bind(
                linker,
                dispatch,
                NativeAbi.Api.DRIVEN_RESERVED_STEP_WITH_RECEIPT,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS, ADDRESS));
        drivenStepWithReceipt = bind(
                linker, dispatch, NativeAbi.Api.DRIVEN_STEP_WITH_RECEIPT, ofInt(ADDRESS, JAVA_FLOAT, ADDRESS, ADDRESS));
        motionModelCopyName = bind(
                linker, dispatch, NativeAbi.Api.MOTION_MODEL_COPY_NAME, ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        motionModelGroundVehicle =
                bind(linker, dispatch, NativeAbi.Api.MOTION_MODEL_GROUND_VEHICLE, ofInt(ADDRESS, ADDRESS));
        motionModelSixDof = bind(linker, dispatch, NativeAbi.Api.MOTION_MODEL_SIX_DOF, ofInt(ADDRESS, ADDRESS));
        motionModelCustom = bind(linker, dispatch, NativeAbi.Api.MOTION_MODEL_CUSTOM, ofInt(ADDRESS, ADDRESS));
        motionModelDestroy = bind(linker, dispatch, NativeAbi.Api.MOTION_MODEL_DESTROY, ofVoid(ADDRESS));
        motionModelStep = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOTION_MODEL_STEP,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS));
        drivenStep = bind(linker, dispatch, NativeAbi.Api.DRIVEN_STEP, ofInt(ADDRESS, JAVA_FLOAT, ADDRESS));
        drivenSchedule = bind(
                linker, dispatch, NativeAbi.Api.DRIVEN_SCHEDULE, ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        drivenReservedStep = bind(
                linker,
                dispatch,
                NativeAbi.Api.DRIVEN_RESERVED_STEP,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS));
        drivenRecover = bind(
                linker, dispatch, NativeAbi.Api.DRIVEN_RECOVER, ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        motionModelDrive = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOTION_MODEL_DRIVE,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS));
        motionModelRegistryCreate = bind(linker, dispatch, NativeAbi.Api.MOTION_MODEL_REGISTRY_CREATE, ofInt(ADDRESS));
        motionModelRegistryDestroy =
                bind(linker, dispatch, NativeAbi.Api.MOTION_MODEL_REGISTRY_DESTROY, ofVoid(ADDRESS));
        motionModelRegistryRegister = bind(
                linker, dispatch, NativeAbi.Api.MOTION_MODEL_REGISTRY_REGISTER, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        motionModelRegistryUnregister =
                bind(linker, dispatch, NativeAbi.Api.MOTION_MODEL_REGISTRY_UNREGISTER, ofInt(ADDRESS, JAVA_LONG));
        motionModelRegistryResolve =
                bind(linker, dispatch, NativeAbi.Api.MOTION_MODEL_REGISTRY_RESOLVE, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        motionModelRegistryCopyIds = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOTION_MODEL_REGISTRY_COPY_IDS,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        motionModelRegistryClear = bind(linker, dispatch, NativeAbi.Api.MOTION_MODEL_REGISTRY_CLEAR, ofInt(ADDRESS));
    }

    public void motionModelCopyName(MemorySegment model, MemorySegment output, long capacity, MemorySegment count) {
        this.context.check(intCall(motionModelCopyName, model, output, capacity, count));
    }

    public MemorySegment motionModelGroundVehicle(MemorySegment a0, Arena arena) {
        return this.context.outputHandle(motionModelGroundVehicle, "motion model", arena, a0);
    }

    public MemorySegment motionModelSixDof(MemorySegment a0, Arena arena) {
        return this.context.outputHandle(motionModelSixDof, "motion model", arena, a0);
    }

    public MemorySegment motionModelCustom(MemorySegment a0, Arena arena) {
        return this.context.outputHandle(motionModelCustom, "motion model", arena, a0);
    }

    public void motionModelDestroy(MemorySegment a0) {
        voidCall(motionModelDestroy, a0);
    }

    public void drivenStepWithReceipt(MemorySegment input, float dt, MemorySegment output, MemorySegment receipt) {
        NativeCallbackOwner.invoke(() -> {
            this.context.check(intCall(drivenStepWithReceipt, input, dt, output, receipt));
            return null;
        });
    }

    public void drivenStep(MemorySegment input, float dt, MemorySegment output) {
        NativeCallbackOwner.invoke(() -> {
            this.context.check(intCall(drivenStep, input, dt, output));
            return null;
        });
    }

    public void drivenSchedule(
            MemorySegment input, MemorySegment settings, MemorySegment points, long capacity, MemorySegment output) {
        NativeCallbackOwner.invoke(() -> {
            this.context.check(intCall(drivenSchedule, input, settings, points, capacity, output));
            return null;
        });
    }

    public void drivenReservedStepWithReceipt(
            MemorySegment input,
            MemorySegment table,
            MemorySegment body,
            float dt,
            MemorySegment output,
            MemorySegment receipt) {
        NativeCallbackOwner.invoke(() -> {
            this.context.check(intCall(drivenReservedStepWithReceipt, input, table, body, dt, output, receipt));
            return null;
        });
    }

    public void drivenReservedStep(
            MemorySegment input, MemorySegment table, MemorySegment body, float dt, MemorySegment output) {
        NativeCallbackOwner.invoke(() -> {
            this.context.check(intCall(drivenReservedStep, input, table, body, dt, output));
            return null;
        });
    }

    public void drivenRecover(
            MemorySegment table, MemorySegment agents, long count, MemorySegment settings, MemorySegment output) {
        NativeCallbackOwner.invoke(() -> {
            this.context.check(intCall(drivenRecover, table, agents, count, settings, output));
            return null;
        });
    }

    public void motionModelDrive(
            MemorySegment model,
            MemorySegment config,
            MemorySegment environment,
            MemorySegment state,
            MemorySegment previous,
            MemorySegment desired,
            float dt,
            MemorySegment result) {
        NativeCallbackOwner.invoke(() -> {
            this.context.check(
                    intCall(motionModelDrive, model, config, environment, state, previous, desired, dt, result));
            return null;
        });
    }

    public void motionModelStep(
            MemorySegment a0, MemorySegment a1, MemorySegment a2, MemorySegment a3, float a4, MemorySegment a5) {
        NativeCallbackOwner.invoke(() -> {
            this.context.check(intCall(motionModelStep, a0, a1, a2, a3, a4, a5));
            return null;
        });
    }

    public MemorySegment motionModelRegistryCreate(Arena arena) {
        return this.context.outputHandle(motionModelRegistryCreate, "motion model", arena);
    }

    public void motionModelRegistryDestroy(MemorySegment a0) {
        voidCall(motionModelRegistryDestroy, a0);
    }

    public void motionModelRegistryRegister(MemorySegment a0, long a1, MemorySegment a2) {
        this.context.check(intCall(motionModelRegistryRegister, a0, a1, a2));
    }

    public int motionModelRegistryUnregister(MemorySegment a0, long a1) {
        return intCall(motionModelRegistryUnregister, a0, a1);
    }

    public int motionModelRegistryResolve(MemorySegment a0, long a1, MemorySegment a2) {
        return intCall(motionModelRegistryResolve, a0, a1, a2);
    }

    public void motionModelRegistryCopyIds(MemorySegment a0, MemorySegment a1, long a2, MemorySegment a3) {
        this.context.check(intCall(motionModelRegistryCopyIds, a0, a1, a2, a3));
    }

    public void motionModelRegistryClear(MemorySegment a0) {
        this.context.check(intCall(motionModelRegistryClear, a0));
    }
}

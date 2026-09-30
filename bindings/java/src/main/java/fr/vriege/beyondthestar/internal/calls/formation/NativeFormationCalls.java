package fr.vriege.beyondthestar.internal.calls.formation;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofVoid;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.voidCall;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.runtime.NativeCallContext;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed formation ABI adapter; execution remains native. */
public final class NativeFormationCalls {
    private final NativeCallContext context;
    private final MethodHandle movingFormationStep;
    private final MethodHandle movingFormationCopyOffsets;
    private final MethodHandle movingFormationBuild;
    private final MethodHandle movingFormationDestroy;
    private final MethodHandle movingFormationInfo;
    private final MethodHandle movingFormationCopyFrames;
    private final MethodHandle movingFormationCopyTracks;
    private final MethodHandle movingFormationCopyPoints;
    private final MethodHandle formationLayout;
    private final MethodHandle formationCreate;
    private final MethodHandle formationDestroy;
    private final MethodHandle formationFrame;
    private final MethodHandle formationAdd;
    private final MethodHandle formationSlots;
    private final MethodHandle formationCosts;
    private final MethodHandle formationNext;
    private final MethodHandle formationExecute;
    private final MethodHandle formationCancel;
    private final MethodHandle formationInfo;
    private final MethodHandle formationCopyAssignments;

    public NativeFormationCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        movingFormationStep = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOVING_FORMATION_STEP,
                ofInt(ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        movingFormationCopyOffsets = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOVING_FORMATION_COPY_OFFSETS,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        movingFormationBuild = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOVING_FORMATION_BUILD,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS));
        movingFormationDestroy =
                bind(linker, dispatch, NativeAbi.Api.MOVING_FORMATION_DESTROY, FunctionDescriptor.ofVoid(ADDRESS));
        movingFormationInfo = bind(linker, dispatch, NativeAbi.Api.MOVING_FORMATION_INFO, ofInt(ADDRESS, ADDRESS));
        movingFormationCopyFrames = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOVING_FORMATION_COPY_FRAMES,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        movingFormationCopyTracks = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOVING_FORMATION_COPY_TRACKS,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        movingFormationCopyPoints = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOVING_FORMATION_COPY_POINTS,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_LONG, ADDRESS));
        formationLayout = bind(
                linker,
                dispatch,
                NativeAbi.Api.FORMATION_LAYOUT,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, JAVA_FLOAT, ADDRESS, ADDRESS, JAVA_LONG));
        formationCreate = bind(linker, dispatch, NativeAbi.Api.FORMATION_CREATE, ofInt(ADDRESS, ADDRESS));
        formationDestroy = bind(linker, dispatch, NativeAbi.Api.FORMATION_DESTROY, ofVoid(ADDRESS));
        formationFrame = bind(linker, dispatch, NativeAbi.Api.FORMATION_FRAME, ofInt(ADDRESS, ADDRESS));
        formationAdd = bind(linker, dispatch, NativeAbi.Api.FORMATION_ADD, ofInt(ADDRESS, ADDRESS));
        formationSlots = bind(linker, dispatch, NativeAbi.Api.FORMATION_SLOTS, ofInt(ADDRESS, ADDRESS, JAVA_LONG));
        formationCosts = bind(linker, dispatch, NativeAbi.Api.FORMATION_COSTS, ofInt(ADDRESS, ADDRESS, JAVA_LONG));
        formationNext = bind(linker, dispatch, NativeAbi.Api.FORMATION_NEXT, ofInt(ADDRESS));
        formationExecute = bind(linker, dispatch, NativeAbi.Api.FORMATION_EXECUTE, ofInt(ADDRESS, JAVA_DOUBLE));
        formationCancel = bind(linker, dispatch, NativeAbi.Api.FORMATION_CANCEL, ofVoid(ADDRESS));
        formationInfo = bind(linker, dispatch, NativeAbi.Api.FORMATION_INFO, ofInt(ADDRESS, ADDRESS));
        formationCopyAssignments = bind(
                linker,
                dispatch,
                NativeAbi.Api.FORMATION_COPY_ASSIGNMENTS,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
    }

    public void movingFormationStep(
            MemorySegment value,
            long point,
            MemorySegment observations,
            long count,
            MemorySegment table,
            long revision,
            MemorySegment execution,
            MemorySegment info,
            MemorySegment next_states,
            MemorySegment next_commands) {
        this.context.check(intCall(
                movingFormationStep,
                value,
                point,
                observations,
                count,
                table,
                revision,
                execution,
                info,
                next_states,
                next_commands));
    }

    public void movingFormationCopyOffsets(MemorySegment value, long first, long count, MemorySegment output) {
        this.context.check(intCall(movingFormationCopyOffsets, value, first, count, output));
    }

    public void movingFormationBuild(
            MemorySegment settings,
            MemorySegment agents,
            long agentCount,
            MemorySegment guide,
            long frameCount,
            MemorySegment table,
            long revision,
            MemorySegment output) {
        this.context.check(intCall(
                movingFormationBuild, settings, agents, agentCount, guide, frameCount, table, revision, output));
    }

    public void movingFormationDestroy(MemorySegment value) {
        voidCall(movingFormationDestroy, value);
    }

    public void movingFormationInfo(MemorySegment value, MemorySegment info) {
        this.context.check(intCall(movingFormationInfo, value, info));
    }

    public void movingFormationCopyFrames(MemorySegment value, long first, long count, MemorySegment output) {
        this.context.check(intCall(movingFormationCopyFrames, value, first, count, output));
    }

    public void movingFormationCopyTracks(MemorySegment value, long first, long count, MemorySegment output) {
        this.context.check(intCall(movingFormationCopyTracks, value, first, count, output));
    }

    public void movingFormationCopyPoints(
            MemorySegment value, long track, long first, long count, MemorySegment output) {
        this.context.check(intCall(movingFormationCopyPoints, value, track, first, count, output));
    }

    public void formationLayout(
            MemorySegment settings,
            MemorySegment frame,
            long count,
            float radius,
            MemorySegment info,
            MemorySegment slots,
            long capacity) {
        this.context.check(intCall(formationLayout, settings, frame, count, radius, info, slots, capacity));
    }

    public void formationCreate(MemorySegment settings, MemorySegment output) {
        this.context.check(intCall(formationCreate, settings, output));
    }

    public void formationDestroy(MemorySegment value) {
        voidCall(formationDestroy, value);
    }

    public void formationFrame(MemorySegment value, MemorySegment frame) {
        this.context.check(intCall(formationFrame, value, frame));
    }

    public void formationAdd(MemorySegment value, MemorySegment agent) {
        this.context.check(intCall(formationAdd, value, agent));
    }

    public void formationSlots(MemorySegment value, MemorySegment slots, long count) {
        this.context.check(intCall(formationSlots, value, slots, count));
    }

    public void formationCosts(MemorySegment value, MemorySegment costs, long count) {
        this.context.check(intCall(formationCosts, value, costs, count));
    }

    public void formationNext(MemorySegment value) {
        this.context.check(intCall(formationNext, value));
    }

    public void formationExecute(MemorySegment value, double timeoutSeconds) {
        this.context.check(intCall(formationExecute, value, timeoutSeconds));
    }

    public void formationCancel(MemorySegment value) {
        voidCall(formationCancel, value);
    }

    public void formationInfo(MemorySegment value, MemorySegment output) {
        this.context.check(intCall(formationInfo, value, output));
    }

    public void formationCopyAssignments(MemorySegment value, long first, long count, MemorySegment output) {
        this.context.check(intCall(formationCopyAssignments, value, first, count, output));
    }
}

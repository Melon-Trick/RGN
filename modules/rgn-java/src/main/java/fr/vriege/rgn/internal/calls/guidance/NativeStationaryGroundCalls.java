package fr.vriege.rgn.internal.calls.guidance;

import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.ofInt;
import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.ofVoid;
import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.voidCall;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.internal.calls.runtime.NativeCallContext;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed stateless proposal transport; all routing and separation stay native. */
public final class NativeStationaryGroundCalls {
    private final NativeCallContext context;
    private final MethodHandle propose;
    private final MethodHandle capacity;
    private final MethodHandle cohortPrepare;
    private final MethodHandle cohortDestroy;
    private final MethodHandle cohortInfo;
    private final MethodHandle cohortMember;
    private final MethodHandle cohortOrder;
    private final MethodHandle cohortPoints;
    private final MethodHandle cohortCandidate;
    private final MethodHandle cohortSourceStatus;

    public NativeStationaryGroundCalls(NativeCallContext context) {
        this.context = context;
        cohortPrepare = bind(
                context.linker(),
                context.dispatch(),
                NativeAbi.Api.STATIONARY_COHORT_PREPARE,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS));
        cohortDestroy =
                bind(context.linker(), context.dispatch(), NativeAbi.Api.STATIONARY_COHORT_DESTROY, ofVoid(ADDRESS));
        cohortInfo = bind(
                context.linker(), context.dispatch(), NativeAbi.Api.STATIONARY_COHORT_INFO, ofInt(ADDRESS, ADDRESS));
        cohortMember = bind(
                context.linker(),
                context.dispatch(),
                NativeAbi.Api.STATIONARY_COHORT_MEMBER,
                ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        cohortOrder = bind(
                context.linker(),
                context.dispatch(),
                NativeAbi.Api.STATIONARY_COHORT_ORDER,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        cohortPoints = bind(
                context.linker(),
                context.dispatch(),
                NativeAbi.Api.STATIONARY_COHORT_POINTS,
                ofInt(ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS));
        cohortCandidate = bind(
                context.linker(),
                context.dispatch(),
                NativeAbi.Api.STATIONARY_COHORT_CANDIDATE,
                ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        cohortSourceStatus = bind(
                context.linker(),
                context.dispatch(),
                NativeAbi.Api.STATIONARY_COHORT_SOURCE_STATUS,
                ofInt(ADDRESS, ADDRESS));

        capacity = bind(
                context.linker(),
                context.dispatch(),
                NativeAbi.Api.STATIONARY_GROUND_CAPACITY,
                ofInt(JAVA_LONG, JAVA_LONG, ADDRESS));
        propose = bind(
                context.linker(),
                context.dispatch(),
                NativeAbi.Api.STATIONARY_GROUND_PROPOSE,
                ofInt(
                        ADDRESS, ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, JAVA_LONG,
                        ADDRESS));
    }

    public long capacity(long bodies, long maximumNodes, MemorySegment output) {
        context.check(intCall(capacity, bodies, maximumNodes, output));
        return output.get(JAVA_LONG, 0);
    }

    public void propose(
            MemorySegment query,
            MemorySegment obstacles,
            long count,
            long stride,
            MemorySegment terrain,
            MemorySegment routing,
            MemorySegment control,
            MemorySegment work,
            MemorySegment output,
            long capacity,
            MemorySegment info) {
        context.check(intCall(
                propose, query, obstacles, count, stride, terrain, routing, control, work, output, capacity, info));
    }

    public MemorySegment cohortPrepare(
            MemorySegment members,
            long count,
            long stride,
            MemorySegment fixed,
            long fixedCount,
            long fixedStride,
            MemorySegment grant,
            MemorySegment control,
            Arena arena) {
        return context.outputHandle(
                cohortPrepare,
                "stationary cohort",
                arena,
                members,
                count,
                stride,
                fixed,
                fixedCount,
                fixedStride,
                grant,
                control);
    }

    public void cohortDestroy(MemorySegment owner) {
        voidCall(cohortDestroy, owner);
    }

    public void cohortInfo(MemorySegment owner, MemorySegment output) {
        context.check(intCall(cohortInfo, owner, output));
    }

    public void cohortMember(MemorySegment owner, long index, MemorySegment output) {
        context.check(intCall(cohortMember, owner, index, output));
    }

    public void cohortOrder(MemorySegment owner, MemorySegment output, long capacity, MemorySegment written) {
        context.check(intCall(cohortOrder, owner, output, capacity, written));
    }

    public void cohortPoints(
            MemorySegment owner, long member, MemorySegment output, long capacity, MemorySegment written) {
        context.check(intCall(cohortPoints, owner, member, output, capacity, written));
    }

    public MemorySegment cohortCandidate(MemorySegment owner, long member, Arena arena) {
        return context.outputHandle(cohortCandidate, "stationary cohort candidate", arena, owner, member);
    }

    public void cohortSourceStatus(MemorySegment owner, MemorySegment output) {
        context.check(intCall(cohortSourceStatus, owner, output));
    }
}

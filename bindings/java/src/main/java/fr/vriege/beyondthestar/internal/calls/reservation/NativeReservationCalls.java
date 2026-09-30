package fr.vriege.beyondthestar.internal.calls.reservation;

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
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed reservation ABI adapter; execution remains native. */
public final class NativeReservationCalls {
    private final NativeCallContext context;
    private final MethodHandle reservationsCreate;
    private final MethodHandle reservationsDestroy;
    private final MethodHandle reservationsAdvance;
    private final MethodHandle reservationsRelease;
    private final MethodHandle reservationsCheck;
    private final MethodHandle reservationsReserve;
    private final MethodHandle reservationsReserveAll;
    private final MethodHandle reservationsSample;
    private final MethodHandle reservationsCheckStep;
    private final MethodHandle reservationsSchedule;
    private final MethodHandle reservationsInfo;
    private final MethodHandle reservationsPublishPrepared;
    private final MethodHandle reservationsPreviewCatalog;
    private final MethodHandle reservationsPublishCatalog;
    private final MethodHandle reservationsPreviewCbs;
    private final MethodHandle reservationsComparePrepared;

    public NativeReservationCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        reservationsCreate = bind(linker, dispatch, NativeAbi.Api.RESERVATIONS_CREATE, ofInt(ADDRESS, ADDRESS));
        reservationsDestroy = bind(linker, dispatch, NativeAbi.Api.RESERVATIONS_DESTROY, ofVoid(ADDRESS));
        reservationsAdvance = bind(
                linker, dispatch, NativeAbi.Api.RESERVATIONS_ADVANCE, ofInt(ADDRESS, JAVA_LONG, JAVA_DOUBLE, ADDRESS));
        reservationsRelease = bind(
                linker, dispatch, NativeAbi.Api.RESERVATIONS_RELEASE, ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        reservationsCheck = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESERVATIONS_CHECK,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_FLOAT, ADDRESS, JAVA_LONG, ADDRESS));
        reservationsReserve = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESERVATIONS_RESERVE,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_FLOAT, ADDRESS, JAVA_LONG, ADDRESS));
        reservationsReserveAll = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESERVATIONS_RESERVE_ALL,
                ofInt(ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS));
        reservationsSample = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESERVATIONS_SAMPLE,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_DOUBLE, ADDRESS));
        reservationsCheckStep = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESERVATIONS_CHECK_STEP,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_FLOAT, ADDRESS, ADDRESS, ADDRESS));
        reservationsSchedule = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESERVATIONS_SCHEDULE,
                ofInt(
                        ADDRESS,
                        JAVA_LONG,
                        JAVA_LONG,
                        JAVA_FLOAT,
                        ADDRESS,
                        JAVA_LONG,
                        ADDRESS,
                        JAVA_LONG,
                        ADDRESS,
                        ADDRESS,
                        ADDRESS,
                        ADDRESS));
        reservationsInfo = bind(linker, dispatch, NativeAbi.Api.RESERVATIONS_INFO, ofInt(ADDRESS, ADDRESS));
        reservationsPublishPrepared = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESERVATIONS_PUBLISH_PREPARED,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        reservationsPreviewCatalog = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESERVATIONS_PREVIEW_CATALOG,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        reservationsPublishCatalog = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESERVATIONS_PUBLISH_CATALOG,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        reservationsPreviewCbs = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESERVATIONS_PREVIEW_CBS,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        reservationsComparePrepared = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESERVATIONS_COMPARE_PREPARED,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
    }

    public void reservationsCreate(MemorySegment settings, MemorySegment output) {
        this.context.check(intCall(reservationsCreate, settings, output));
    }

    public void reservationsDestroy(MemorySegment value) {
        voidCall(reservationsDestroy, value);
    }

    public void reservationsAdvance(MemorySegment value, long revision, double seconds, MemorySegment status) {
        this.context.check(intCall(reservationsAdvance, value, revision, seconds, status));
    }

    public void reservationsRelease(MemorySegment value, long revision, long agent, MemorySegment status) {
        this.context.check(intCall(reservationsRelease, value, revision, agent, status));
    }

    public void reservationsCheck(
            MemorySegment value,
            long revision,
            long agent,
            float radius,
            MemorySegment points,
            long count,
            MemorySegment output) {
        this.context.check(intCall(reservationsCheck, value, revision, agent, radius, points, count, output));
    }

    public void reservationsSample(
            MemorySegment value, long revision, long agent, double seconds, MemorySegment output) {
        this.context.check(intCall(reservationsSample, value, revision, agent, seconds, output));
    }

    public void reservationsCheckStep(
            MemorySegment value,
            long revision,
            long agent,
            float radius,
            MemorySegment from,
            MemorySegment to,
            MemorySegment output) {
        this.context.check(intCall(reservationsCheckStep, value, revision, agent, radius, from, to, output));
    }

    public void reservationsReserveAll(
            MemorySegment value, long revision, MemorySegment requests, long count, MemorySegment output) {
        this.context.check(intCall(reservationsReserveAll, value, revision, requests, count, output));
    }

    public void reservationsReserve(
            MemorySegment value,
            long revision,
            long agent,
            float radius,
            MemorySegment points,
            long count,
            MemorySegment output) {
        this.context.check(intCall(reservationsReserve, value, revision, agent, radius, points, count, output));
    }

    public void reservationsSchedule(
            MemorySegment value,
            long revision,
            long agent,
            float radius,
            MemorySegment points,
            long count,
            MemorySegment scheduled,
            long capacity,
            MemorySegment scheduledCount,
            MemorySegment delaySeconds,
            MemorySegment attempts,
            MemorySegment output) {
        this.context.check(intCall(
                reservationsSchedule,
                value,
                revision,
                agent,
                radius,
                points,
                count,
                scheduled,
                capacity,
                scheduledCount,
                delaySeconds,
                attempts,
                output));
    }

    public void reservationsInfo(MemorySegment value, MemorySegment output) {
        this.context.check(intCall(reservationsInfo, value, output));
    }

    public void reservationsComparePrepared(
            MemorySegment table,
            MemorySegment agents,
            long count,
            MemorySegment policy,
            MemorySegment traffic,
            MemorySegment recovery,
            MemorySegment current,
            MemorySegment candidate,
            MemorySegment info) {
        NativeCallbackOwner.invoke(() -> {
            this.context.check(intCall(
                    reservationsComparePrepared,
                    table,
                    agents,
                    count,
                    policy,
                    traffic,
                    recovery,
                    current,
                    candidate,
                    info));
            return null;
        });
    }

    public void reservationsCatalog(
            boolean preview,
            MemorySegment table,
            MemorySegment agents,
            long count,
            MemorySegment settings,
            MemorySegment output) {
        this.context.check(intCall(
                preview ? reservationsPreviewCatalog : reservationsPublishCatalog,
                table,
                agents,
                count,
                settings,
                output));
    }

    public void reservationsPreviewCbs(
            MemorySegment table, MemorySegment agents, long count, MemorySegment settings, MemorySegment output) {
        this.context.check(intCall(reservationsPreviewCbs, table, agents, count, settings, output));
    }

    public void reservationsPublishPrepared(
            MemorySegment table, MemorySegment agents, long count, MemorySegment settings, MemorySegment output) {
        this.context.check(intCall(reservationsPublishPrepared, table, agents, count, settings, output));
    }
}

package fr.vriege.beyondthestar.internal.calls.congestion;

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
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed congestion ABI adapter; execution remains native. */
public final class NativeCongestionCalls {
    private final NativeCallContext context;
    private final MethodHandle trafficCompareForecasts;
    private final MethodHandle congestionCollect;
    private final MethodHandle congestionCreate;
    private final MethodHandle congestionDestroy;
    private final MethodHandle congestionAdvance;
    private final MethodHandle congestionObserve;
    private final MethodHandle congestionCapture;
    private final MethodHandle congestionObservations;

    public NativeCongestionCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        trafficCompareForecasts = bind(
                linker,
                dispatch,
                NativeAbi.Api.TRAFFIC_COMPARE_FORECASTS,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        congestionCollect = bind(
                linker,
                dispatch,
                NativeAbi.Api.CONGESTION_COLLECT,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_LONG, JAVA_DOUBLE, ADDRESS, JAVA_LONG));
        congestionCreate = bind(linker, dispatch, NativeAbi.Api.CONGESTION_CREATE, ofInt(ADDRESS, ADDRESS));
        congestionDestroy = bind(linker, dispatch, NativeAbi.Api.CONGESTION_DESTROY, ofVoid(ADDRESS));
        congestionAdvance = bind(
                linker,
                dispatch,
                NativeAbi.Api.CONGESTION_ADVANCE,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_LONG, JAVA_DOUBLE));
        congestionObserve = bind(
                linker, dispatch, NativeAbi.Api.CONGESTION_OBSERVE, ofInt(ADDRESS, JAVA_LONG, ADDRESS, JAVA_FLOAT));
        congestionCapture = bind(linker, dispatch, NativeAbi.Api.CONGESTION_CAPTURE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        congestionObservations = bind(
                linker, dispatch, NativeAbi.Api.CONGESTION_OBSERVATIONS, ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
    }

    public void trafficCompareForecasts(
            MemorySegment current,
            MemorySegment candidate,
            MemorySegment traffic,
            MemorySegment settings,
            MemorySegment execution,
            MemorySegment output) {
        this.context.check(intCall(trafficCompareForecasts, current, candidate, traffic, settings, execution, output));
    }

    public void congestionCollect(
            MemorySegment source,
            long domain,
            long identity,
            long revision,
            double seconds,
            MemorySegment rows,
            long count) {
        this.context.check(intCall(congestionCollect, source, domain, identity, revision, seconds, rows, count));
    }

    public void congestionCreate(MemorySegment settings, MemorySegment output) {
        this.context.check(intCall(congestionCreate, settings, output));
    }

    public void congestionDestroy(MemorySegment value) {
        voidCall(congestionDestroy, value);
    }

    public void congestionAdvance(MemorySegment value, long domain, long source, long revision, double seconds) {
        this.context.check(intCall(congestionAdvance, value, domain, source, revision, seconds));
    }

    public void congestionObserve(MemorySegment value, long id, MemorySegment bounds, float pressure) {
        this.context.check(intCall(congestionObserve, value, id, bounds, pressure));
    }

    public void congestionCapture(MemorySegment value, MemorySegment base, MemorySegment output) {
        this.context.check(intCall(congestionCapture, value, base, output));
    }

    public void congestionObservations(MemorySegment value, MemorySegment output, long capacity, MemorySegment count) {
        this.context.check(intCall(congestionObservations, value, output, capacity, count));
    }
}

package fr.vriege.beyondthestar.internal.calls.navigator;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofVoid;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.voidCall;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.runtime.NativeCallContext;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import java.lang.foreign.Arena;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed navigator ABI adapter; execution remains native. */
public final class NativeNavigatorCalls {
    private final NativeCallContext context;
    private final MethodHandle navigatorCreate;
    private final MethodHandle navigatorDestroy;
    private final MethodHandle navigatorRequest;
    private final MethodHandle navigatorUpdateTarget;
    private final MethodHandle navigatorAppendDestination;
    private final MethodHandle navigatorLookTarget;
    private final MethodHandle navigatorStop;
    private final MethodHandle navigatorCancel;
    private final MethodHandle navigatorReset;
    private final MethodHandle navigatorUpdate;
    private final MethodHandle navigatorInfo;
    private final MethodHandle navigatorDrainEvents;
    private final MethodHandle navigatorEventsDestroy;
    private final MethodHandle navigatorEventsCount;
    private final MethodHandle navigatorEvent;
    private final MethodHandle navigatorEventMessage;

    public NativeNavigatorCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        navigatorCreate = bind(
                linker,
                dispatch,
                NativeAbi.Api.NAVIGATOR_CREATE,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        navigatorDestroy = bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_DESTROY, ofVoid(ADDRESS));
        navigatorRequest = bind(
                linker,
                dispatch,
                NativeAbi.Api.NAVIGATOR_REQUEST,
                ofInt(ADDRESS, JAVA_INT, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        navigatorUpdateTarget =
                bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_UPDATE_TARGET, ofInt(ADDRESS, ADDRESS, ADDRESS));
        navigatorAppendDestination =
                bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_APPEND_DESTINATION, ofInt(ADDRESS, ADDRESS, ADDRESS));
        navigatorLookTarget =
                bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_LOOK_TARGET, ofInt(ADDRESS, ADDRESS, ADDRESS));
        navigatorStop = bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_STOP, ofInt(ADDRESS, ADDRESS));
        navigatorCancel = bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_CANCEL, ofInt(ADDRESS, ADDRESS));
        navigatorReset = bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_RESET, ofInt(ADDRESS));
        navigatorUpdate =
                bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_UPDATE, ofInt(ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS));
        navigatorInfo = bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_INFO, ofInt(ADDRESS, ADDRESS));
        navigatorDrainEvents = bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_DRAIN_EVENTS, ofInt(ADDRESS, ADDRESS));
        navigatorEventsDestroy = bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_EVENTS_DESTROY, ofVoid(ADDRESS));
        navigatorEventsCount = bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_EVENTS_COUNT, ofInt(ADDRESS, ADDRESS));
        navigatorEvent = bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_EVENT, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        navigatorEventMessage = bind(
                linker,
                dispatch,
                NativeAbi.Api.NAVIGATOR_EVENT_MESSAGE,
                ofInt(ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS));
    }

    public MemorySegment navigatorCreate(
            MemorySegment world,
            MemorySegment scheduler,
            MemorySegment modifiers,
            MemorySegment agent,
            MemorySegment controller,
            Arena arena) {
        return this.context.outputHandle(
                navigatorCreate, "navigator_create", arena, world, scheduler, modifiers, agent, controller);
    }

    public void navigatorDestroy(MemorySegment navigator) {
        voidCall(navigatorDestroy, navigator);
    }

    public void navigatorRequest(
            MemorySegment navigator,
            int kind,
            MemorySegment position,
            MemorySegment destinations,
            long count,
            MemorySegment settings,
            MemorySegment output) {
        this.context.check(intCall(navigatorRequest, navigator, kind, position, destinations, count, settings, output));
    }

    public void navigatorUpdateTarget(MemorySegment navigator, MemorySegment target, MemorySegment accepted) {
        this.context.check(intCall(navigatorUpdateTarget, navigator, target, accepted));
    }

    public void navigatorAppendDestination(MemorySegment navigator, MemorySegment destination, MemorySegment accepted) {
        this.context.check(intCall(navigatorAppendDestination, navigator, destination, accepted));
    }

    public void navigatorLookTarget(MemorySegment navigator, MemorySegment target, MemorySegment accepted) {
        this.context.check(intCall(navigatorLookTarget, navigator, target, accepted));
    }

    public void navigatorStop(MemorySegment navigator, MemorySegment accepted) {
        this.context.check(intCall(navigatorStop, navigator, accepted));
    }

    public void navigatorCancel(MemorySegment navigator, MemorySegment accepted) {
        this.context.check(intCall(navigatorCancel, navigator, accepted));
    }

    public void navigatorReset(MemorySegment navigator) {
        this.context.check(intCall(navigatorReset, navigator));
    }

    public void navigatorUpdate(MemorySegment navigator, MemorySegment state, float delta_time, MemorySegment output) {
        this.context.check(intCall(navigatorUpdate, navigator, state, delta_time, output));
    }

    public void navigatorInfo(MemorySegment navigator, MemorySegment output) {
        this.context.check(intCall(navigatorInfo, navigator, output));
    }

    public MemorySegment navigatorDrainEvents(MemorySegment navigator, Arena arena) {
        return this.context.outputHandle(navigatorDrainEvents, "navigator_drain_events", arena, navigator);
    }

    public void navigatorEventsDestroy(MemorySegment events) {
        voidCall(navigatorEventsDestroy, events);
    }

    public void navigatorEventsCount(MemorySegment events, MemorySegment count) {
        this.context.check(intCall(navigatorEventsCount, events, count));
    }

    public void navigatorEvent(MemorySegment events, long index, MemorySegment output) {
        this.context.check(intCall(navigatorEvent, events, index, output));
    }

    public void navigatorEventMessage(
            MemorySegment events, long index, MemorySegment output, long capacity, MemorySegment count) {
        this.context.check(intCall(navigatorEventMessage, events, index, output, capacity, count));
    }
}

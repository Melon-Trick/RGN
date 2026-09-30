package fr.vriege.beyondthestar.internal.calls.avoidance;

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
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed avoidance ABI adapter; execution remains native. */
public final class NativeAvoidanceCalls {
    private final NativeCallContext context;
    private final MethodHandle avoidanceBeginIntentStep;
    private final MethodHandle avoidanceFinishIntentStep;
    private final MethodHandle avoidanceCaptureIntents;
    private final MethodHandle preparedAvoidanceIntentsExecute;
    private final MethodHandle preparedAvoidanceIntentsInfo;
    private final MethodHandle preparedAvoidanceIntentsDestroy;
    private final MethodHandle avoidanceRetainPreparedIntents;
    private final MethodHandle avoidanceAdmitPreparedIntents;
    private final MethodHandle avoidanceStepIntents;
    private final MethodHandle avoidanceMotionState;
    private final MethodHandle avoidanceObserveMotion;
    private final MethodHandle avoidanceUpdateMotion;
    private final MethodHandle avoidanceClearMotion;
    private final MethodHandle avoidanceLastStep;
    private final MethodHandle orcaCreate;
    private final MethodHandle contextSteeringCreate;
    private final MethodHandle avoidanceDestroy;
    private final MethodHandle orcaAddAgent;
    private final MethodHandle contextSteeringAddAgent;
    private final MethodHandle contextSteeringAddObstacle;
    private final MethodHandle avoidanceRemoveAgent;
    private final MethodHandle avoidanceGetAgentCount;
    private final MethodHandle avoidanceSetPosition;
    private final MethodHandle avoidanceSetPreferredVelocity;
    private final MethodHandle contextSteeringSetVelocity;
    private final MethodHandle avoidanceSetShape;
    private final MethodHandle avoidanceGetAgentState;
    private final MethodHandle avoidanceStep;
    private final MethodHandle contextSteeringSetPair;
    private final MethodHandle contextSteeringClearPair;
    private final MethodHandle avoidanceSetIntent;

    public NativeAvoidanceCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        avoidanceBeginIntentStep = bind(
                linker,
                dispatch,
                NativeAbi.Api.AVOIDANCE_BEGIN_INTENT_STEP,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, JAVA_INT, ADDRESS, ADDRESS));
        avoidanceFinishIntentStep = bind(
                linker,
                dispatch,
                NativeAbi.Api.AVOIDANCE_FINISH_INTENT_STEP,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        avoidanceCaptureIntents = bind(
                linker,
                dispatch,
                NativeAbi.Api.AVOIDANCE_CAPTURE_INTENTS,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, JAVA_INT, JAVA_INT, ADDRESS, ADDRESS));
        preparedAvoidanceIntentsExecute =
                bind(linker, dispatch, NativeAbi.Api.PREPARED_AVOIDANCE_INTENTS_EXECUTE, ofInt(ADDRESS));
        preparedAvoidanceIntentsInfo =
                bind(linker, dispatch, NativeAbi.Api.PREPARED_AVOIDANCE_INTENTS_INFO, ofInt(ADDRESS, ADDRESS, ADDRESS));
        preparedAvoidanceIntentsDestroy =
                bind(linker, dispatch, NativeAbi.Api.PREPARED_AVOIDANCE_INTENTS_DESTROY, ofInt(ADDRESS));
        avoidanceRetainPreparedIntents = bind(
                linker, dispatch, NativeAbi.Api.AVOIDANCE_RETAIN_PREPARED_INTENTS, ofInt(ADDRESS, ADDRESS, ADDRESS));
        avoidanceAdmitPreparedIntents = bind(
                linker,
                dispatch,
                NativeAbi.Api.AVOIDANCE_ADMIT_PREPARED_INTENTS,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS));
        avoidanceStepIntents = bind(
                linker,
                dispatch,
                NativeAbi.Api.AVOIDANCE_STEP_INTENTS,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        avoidanceMotionState =
                bind(linker, dispatch, NativeAbi.Api.AVOIDANCE_MOTION_STATE, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        avoidanceObserveMotion = bind(
                linker,
                dispatch,
                NativeAbi.Api.AVOIDANCE_OBSERVE_MOTION,
                ofInt(ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS));
        avoidanceUpdateMotion =
                bind(linker, dispatch, NativeAbi.Api.AVOIDANCE_UPDATE_MOTION, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        avoidanceClearMotion = bind(linker, dispatch, NativeAbi.Api.AVOIDANCE_CLEAR_MOTION, ofInt(ADDRESS, JAVA_LONG));
        avoidanceLastStep = bind(linker, dispatch, NativeAbi.Api.AVOIDANCE_LAST_STEP, ofInt(ADDRESS, ADDRESS));
        orcaCreate = bind(linker, dispatch, NativeAbi.Api.ORCA_CREATE, ofInt(ADDRESS, ADDRESS));
        contextSteeringCreate = bind(linker, dispatch, NativeAbi.Api.CONTEXT_STEERING_CREATE, ofInt(ADDRESS, ADDRESS));
        avoidanceDestroy = bind(linker, dispatch, NativeAbi.Api.AVOIDANCE_DESTROY, ofVoid(ADDRESS));
        orcaAddAgent = bind(linker, dispatch, NativeAbi.Api.ORCA_ADD_AGENT, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        contextSteeringAddAgent = bind(
                linker, dispatch, NativeAbi.Api.CONTEXT_STEERING_ADD_AGENT, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        contextSteeringAddObstacle = bind(
                linker,
                dispatch,
                NativeAbi.Api.CONTEXT_STEERING_ADD_OBSTACLE,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        avoidanceRemoveAgent = bind(linker, dispatch, NativeAbi.Api.AVOIDANCE_REMOVE_AGENT, ofInt(ADDRESS, JAVA_LONG));
        avoidanceGetAgentCount =
                bind(linker, dispatch, NativeAbi.Api.AVOIDANCE_GET_AGENT_COUNT, ofInt(ADDRESS, ADDRESS));
        avoidanceSetPosition =
                bind(linker, dispatch, NativeAbi.Api.AVOIDANCE_SET_POSITION, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        avoidanceSetPreferredVelocity = bind(
                linker, dispatch, NativeAbi.Api.AVOIDANCE_SET_PREFERRED_VELOCITY, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        contextSteeringSetVelocity =
                bind(linker, dispatch, NativeAbi.Api.CONTEXT_STEERING_SET_VELOCITY, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        avoidanceSetShape =
                bind(linker, dispatch, NativeAbi.Api.AVOIDANCE_SET_SHAPE, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        avoidanceGetAgentState =
                bind(linker, dispatch, NativeAbi.Api.AVOIDANCE_GET_AGENT_STATE, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        avoidanceStep = bind(linker, dispatch, NativeAbi.Api.AVOIDANCE_STEP, ofInt(ADDRESS, ADDRESS, JAVA_FLOAT));
        contextSteeringSetPair = bind(
                linker,
                dispatch,
                NativeAbi.Api.CONTEXT_STEERING_SET_PAIR,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        contextSteeringClearPair =
                bind(linker, dispatch, NativeAbi.Api.CONTEXT_STEERING_CLEAR_PAIR, ofInt(ADDRESS, JAVA_LONG, JAVA_LONG));
        avoidanceSetIntent =
                bind(linker, dispatch, NativeAbi.Api.AVOIDANCE_SET_INTENT, ofInt(ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
    }

    public void avoidanceBeginIntentStep(
            MemorySegment system,
            MemorySegment sources,
            long count,
            MemorySegment settings,
            int thread,
            MemorySegment work,
            MemorySegment info) {
        this.context.check(intCall(avoidanceBeginIntentStep, system, sources, count, settings, thread, work, info));
    }

    public void avoidanceFinishIntentStep(
            MemorySegment system,
            MemorySegment work,
            MemorySegment sources,
            long count,
            MemorySegment settings,
            MemorySegment info) {
        this.context.check(intCall(avoidanceFinishIntentStep, system, work, sources, count, settings, info));
    }

    public void avoidanceCaptureIntents(
            MemorySegment system,
            MemorySegment sources,
            long count,
            MemorySegment settings,
            int start,
            int thread,
            MemorySegment work,
            MemorySegment info) {
        this.context.check(
                intCall(avoidanceCaptureIntents, system, sources, count, settings, start, thread, work, info));
    }

    public void preparedAvoidanceIntentsExecute(MemorySegment work) {
        this.context.check(intCall(preparedAvoidanceIntentsExecute, work));
    }

    public void preparedAvoidanceIntentsInfo(MemorySegment work, MemorySegment ready, MemorySegment info) {
        this.context.check(intCall(preparedAvoidanceIntentsInfo, work, ready, info));
    }

    public void preparedAvoidanceIntentsDestroy(MemorySegment work) {
        this.context.check(intCall(preparedAvoidanceIntentsDestroy, work));
    }

    public void avoidanceRetainPreparedIntents(MemorySegment system, MemorySegment work, MemorySegment retained) {
        this.context.check(intCall(avoidanceRetainPreparedIntents, system, work, retained));
    }

    public void avoidanceAdmitPreparedIntents(
            MemorySegment system,
            MemorySegment work,
            MemorySegment sources,
            long count,
            MemorySegment settings,
            long elapsed,
            MemorySegment info) {
        this.context.check(
                intCall(avoidanceAdmitPreparedIntents, system, work, sources, count, settings, elapsed, info));
    }

    public void avoidanceStepIntents(
            MemorySegment system, MemorySegment sources, long count, MemorySegment settings, MemorySegment output) {
        this.context.check(intCall(avoidanceStepIntents, system, sources, count, settings, output));
    }

    public void avoidanceMotionState(MemorySegment value, long agent, MemorySegment output) {
        this.context.check(intCall(avoidanceMotionState, value, agent, output));
    }

    public void avoidanceObserveMotion(
            MemorySegment value, long agent, MemorySegment profile, MemorySegment state, MemorySegment settings) {
        this.context.check(intCall(avoidanceObserveMotion, value, agent, profile, state, settings));
    }

    public void avoidanceUpdateMotion(MemorySegment value, long agent, MemorySegment state) {
        this.context.check(intCall(avoidanceUpdateMotion, value, agent, state));
    }

    public void avoidanceClearMotion(MemorySegment value, long agent) {
        this.context.check(intCall(avoidanceClearMotion, value, agent));
    }

    public void avoidanceLastStep(MemorySegment value, MemorySegment output) {
        this.context.check(intCall(avoidanceLastStep, value, output));
    }

    public void orcaCreate(MemorySegment settings, MemorySegment output) {
        this.context.check(intCall(orcaCreate, settings, output));
    }

    public void contextSteeringCreate(MemorySegment settings, MemorySegment output) {
        this.context.check(intCall(contextSteeringCreate, settings, output));
    }

    public void avoidanceDestroy(MemorySegment system) {
        voidCall(avoidanceDestroy, system);
    }

    public void orcaAddAgent(
            MemorySegment system, MemorySegment position, MemorySegment settings, MemorySegment output) {
        this.context.check(intCall(orcaAddAgent, system, position, settings, output));
    }

    public void contextSteeringAddAgent(
            MemorySegment system, MemorySegment position, MemorySegment settings, MemorySegment output) {
        this.context.check(intCall(contextSteeringAddAgent, system, position, settings, output));
    }

    public void contextSteeringAddObstacle(
            MemorySegment system,
            MemorySegment position,
            MemorySegment shape,
            MemorySegment velocity,
            MemorySegment output) {
        this.context.check(intCall(contextSteeringAddObstacle, system, position, shape, velocity, output));
    }

    public void avoidanceRemoveAgent(MemorySegment system, long agent) {
        this.context.check(intCall(avoidanceRemoveAgent, system, agent));
    }

    public void avoidanceGetAgentCount(MemorySegment system, MemorySegment output) {
        this.context.check(intCall(avoidanceGetAgentCount, system, output));
    }

    public void avoidanceSetPosition(MemorySegment system, long agent, MemorySegment position) {
        this.context.check(intCall(avoidanceSetPosition, system, agent, position));
    }

    public void avoidanceSetPreferredVelocity(MemorySegment system, long agent, MemorySegment velocity) {
        this.context.check(intCall(avoidanceSetPreferredVelocity, system, agent, velocity));
    }

    public void contextSteeringSetVelocity(MemorySegment system, long agent, MemorySegment velocity) {
        this.context.check(intCall(contextSteeringSetVelocity, system, agent, velocity));
    }

    public void avoidanceSetShape(MemorySegment system, long agent, MemorySegment shape) {
        this.context.check(intCall(avoidanceSetShape, system, agent, shape));
    }

    public void avoidanceGetAgentState(MemorySegment system, long agent, MemorySegment output) {
        this.context.check(intCall(avoidanceGetAgentState, system, agent, output));
    }

    public void avoidanceStep(MemorySegment system, MemorySegment volume, float boundaryPadding) {
        this.context.check(intCall(avoidanceStep, system, volume, boundaryPadding));
    }

    public void contextSteeringSetPair(MemorySegment system, long observer, long neighbour, MemorySegment parameters) {
        this.context.check(intCall(contextSteeringSetPair, system, observer, neighbour, parameters));
    }

    public void contextSteeringClearPair(MemorySegment system, long observer, long neighbour) {
        this.context.check(intCall(contextSteeringClearPair, system, observer, neighbour));
    }

    public void avoidanceSetIntent(MemorySegment system, long agent, MemorySegment intent, MemorySegment forward) {
        this.context.check(intCall(avoidanceSetIntent, system, agent, intent, forward));
    }
}

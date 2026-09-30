package fr.vriege.beyondthestar.internal.calls.engine.agents;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;

import fr.vriege.beyondthestar.internal.calls.runtime.NativeCallContext;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import java.lang.foreign.Arena;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed engineAgents ABI adapter; execution remains native. */
public final class NativeEngineAgentsCalls {
    private final NativeCallContext context;
    private final MethodHandle engineAgentCreateConfigured;
    private final MethodHandle engineSetBraking;
    private final MethodHandle engineAgentCreate;
    private final MethodHandle engineAgentDestroy;
    private final MethodHandle engineCancel;
    private final MethodHandle engineUpdate;
    private final MethodHandle engineGetStatus;
    private final MethodHandle engineGetRoute;
    private final MethodHandle engineGetMotionPlan;

    public NativeEngineAgentsCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        engineAgentCreateConfigured = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_AGENT_CREATE_CONFIGURED,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        engineSetBraking = bind(linker, dispatch, NativeAbi.Api.ENGINE_SET_BRAKING, ofInt(ADDRESS, ADDRESS, JAVA_INT));
        engineAgentCreate =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_AGENT_CREATE, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        engineAgentDestroy = bind(linker, dispatch, NativeAbi.Api.ENGINE_AGENT_DESTROY, ofInt(ADDRESS, ADDRESS));
        engineCancel = bind(linker, dispatch, NativeAbi.Api.ENGINE_CANCEL, ofInt(ADDRESS, ADDRESS));
        engineUpdate = bind(
                linker, dispatch, NativeAbi.Api.ENGINE_UPDATE, ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS));
        engineGetStatus = bind(linker, dispatch, NativeAbi.Api.ENGINE_GET_STATUS, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineGetRoute = bind(linker, dispatch, NativeAbi.Api.ENGINE_GET_ROUTE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineGetMotionPlan =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_GET_MOTION_PLAN, ofInt(ADDRESS, ADDRESS, ADDRESS));
    }

    public void engineAgentCreateConfigured(
            MemorySegment engine,
            MemorySegment agent,
            MemorySegment movement,
            MemorySegment observation,
            MemorySegment output) {
        this.context.check(intCall(engineAgentCreateConfigured, engine, agent, movement, observation, output));
    }

    public void engineSetBraking(MemorySegment engine, MemorySegment agent, boolean braking) {
        this.context.check(intCall(engineSetBraking, engine, agent, braking ? 1 : 0));
    }

    public void engineAgentCreate(
            MemorySegment engine, MemorySegment agent, MemorySegment movement, MemorySegment outputAgent) {
        this.context.check(intCall(engineAgentCreate, engine, agent, movement, outputAgent));
    }

    public void engineAgentDestroy(MemorySegment engine, MemorySegment agent) {
        this.context.check(intCall(engineAgentDestroy, engine, agent));
    }

    public void engineCancel(MemorySegment engine, MemorySegment agent) {
        this.context.check(intCall(engineCancel, engine, agent));
    }

    public void engineUpdate(
            MemorySegment engine,
            MemorySegment agent,
            MemorySegment state,
            float deltaTime,
            MemorySegment outputFrame) {
        this.context.check(intCall(engineUpdate, engine, agent, state, deltaTime, outputFrame));
    }

    public void engineStatus(MemorySegment engine, MemorySegment agent, MemorySegment outputFrame) {
        this.context.check(intCall(engineGetStatus, engine, agent, outputFrame));
    }

    public MemorySegment engineRoute(MemorySegment engine, MemorySegment agent, Arena arena) {
        return this.context.outputHandle(engineGetRoute, "navigation engine route", arena, engine, agent);
    }

    public MemorySegment engineMotionPlan(MemorySegment engine, MemorySegment agent, Arena arena) {
        return this.context.outputHandle(engineGetMotionPlan, "active motion plan", arena, engine, agent);
    }
}

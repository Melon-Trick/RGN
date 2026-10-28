package fr.vriege.rgn.internal.calls.engine.world;

import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.ofInt;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.internal.calls.runtime.NativeCallContext;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.framework.ownership.NativeCallbackOwner;
import java.lang.foreign.Arena;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed engineWorld ABI adapter; execution remains native. */
public final class NativeEngineWorldCalls {
    private final NativeCallContext context;
    private final MethodHandle engineAddProvider;
    private final MethodHandle engineAddVolume;
    private final MethodHandle engineBuildSurface;
    private final MethodHandle engineBuildGround;
    private final MethodHandle engineReplaceGround;
    private final MethodHandle engineRemoveRegion;
    private final MethodHandle engineSetDomainRoutes;
    private final MethodHandle engineCaptureGroundDebug;
    private final MethodHandle engineGetGroundInfo;
    private final MethodHandle engineBuildVolume;
    private final MethodHandle engineConnectRegions;
    private final MethodHandle engineConnectGuidedRegions;
    private final MethodHandle engineBuildGroundLod;
    private final MethodHandle engineBuildGroundStream;
    private final MethodHandle engineSynchronizeGroundStream;
    private final MethodHandle engineGetGroundStreamState;
    private final MethodHandle engineNotifyChanged;
    private final MethodHandle engineObserveTemporaryObstacle;
    private final MethodHandle engineRemoveTemporaryObstacle;

    public NativeEngineWorldCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        engineAddProvider = bind(linker, dispatch, NativeAbi.Api.ENGINE_ADD_PROVIDER, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineAddVolume = bind(linker, dispatch, NativeAbi.Api.ENGINE_ADD_VOLUME, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineBuildSurface = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_BUILD_SURFACE,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        engineBuildGround = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_BUILD_GROUND,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS));
        engineReplaceGround = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_REPLACE_GROUND,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS));
        engineRemoveRegion = bind(linker, dispatch, NativeAbi.Api.ENGINE_REMOVE_REGION, ofInt(ADDRESS, ADDRESS));
        engineSetDomainRoutes =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_SET_DOMAIN_ROUTES, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineCaptureGroundDebug =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_CAPTURE_GROUND_DEBUG, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineGetGroundInfo =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_GET_GROUND_INFO, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineBuildVolume = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_BUILD_VOLUME,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        engineConnectRegions =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_CONNECT_REGIONS, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineConnectGuidedRegions = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_CONNECT_GUIDED_REGIONS,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS));
        engineBuildGroundLod = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_BUILD_GROUND_LOD,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        engineBuildGroundStream = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_BUILD_GROUND_STREAM,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        engineSynchronizeGroundStream = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_SYNCHRONIZE_GROUND_STREAM,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        engineGetGroundStreamState =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_GET_GROUND_STREAM_STATE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineNotifyChanged = bind(linker, dispatch, NativeAbi.Api.ENGINE_NOTIFY_CHANGED, ofInt(ADDRESS, ADDRESS));
        engineObserveTemporaryObstacle = bind(
                linker, dispatch, NativeAbi.Api.ENGINE_OBSERVE_TEMPORARY_OBSTACLE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineRemoveTemporaryObstacle =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_REMOVE_TEMPORARY_OBSTACLE, ofInt(ADDRESS, JAVA_LONG));
    }

    public void engineAddProvider(MemorySegment engine, MemorySegment provider, MemorySegment output) {
        NativeCallbackOwner.invoke(() -> {
            this.context.check(intCall(engineAddProvider, engine, provider, output));
            return null;
        });
    }

    public void engineAddVolume(MemorySegment engine, MemorySegment volume, MemorySegment outputRegion) {
        this.context.check(intCall(engineAddVolume, engine, volume, outputRegion));
    }

    public void engineBuildVolume(
            MemorySegment engine,
            MemorySegment triangles,
            long triangleCount,
            MemorySegment settings,
            MemorySegment outputRegion) {
        this.context.check(intCall(engineBuildVolume, engine, triangles, triangleCount, settings, outputRegion));
    }

    public void engineBuildSurface(
            MemorySegment engine,
            MemorySegment triangles,
            long triangleCount,
            MemorySegment settings,
            MemorySegment outputRegion) {
        this.context.check(intCall(engineBuildSurface, engine, triangles, triangleCount, settings, outputRegion));
    }

    public void engineBuildGround(
            MemorySegment engine,
            MemorySegment triangles,
            long triangleCount,
            MemorySegment bounds,
            MemorySegment settings,
            MemorySegment outputRegion) {
        this.context.check(
                intCall(engineBuildGround, engine, triangles, triangleCount, bounds, settings, outputRegion));
    }

    public void engineReplaceGround(
            MemorySegment engine,
            MemorySegment region,
            MemorySegment triangles,
            long triangleCount,
            MemorySegment bounds,
            MemorySegment settings,
            MemorySegment outputRegion) {
        this.context.check(
                intCall(engineReplaceGround, engine, region, triangles, triangleCount, bounds, settings, outputRegion));
    }

    public void engineBuildGroundStream(
            MemorySegment engine,
            MemorySegment triangles,
            long triangleCount,
            MemorySegment bounds,
            MemorySegment groundSettings,
            MemorySegment streamingSettings,
            MemorySegment outputRegion,
            MemorySegment outputUpdate) {
        this.context.check(intCall(
                engineBuildGroundStream,
                engine,
                triangles,
                triangleCount,
                bounds,
                groundSettings,
                streamingSettings,
                outputRegion,
                outputUpdate));
    }

    public void engineSynchronizeGroundStream(
            MemorySegment engine,
            MemorySegment region,
            MemorySegment triangles,
            long triangleCount,
            MemorySegment bounds,
            MemorySegment groundSettings,
            MemorySegment streamingSettings,
            MemorySegment outputUpdate) {
        this.context.check(intCall(
                engineSynchronizeGroundStream,
                engine,
                region,
                triangles,
                triangleCount,
                bounds,
                groundSettings,
                streamingSettings,
                outputUpdate));
    }

    public void engineGetGroundStreamState(MemorySegment engine, MemorySegment region, MemorySegment output) {
        this.context.check(intCall(engineGetGroundStreamState, engine, region, output));
    }

    public void engineRemoveRegion(MemorySegment engine, MemorySegment region) {
        this.context.check(intCall(engineRemoveRegion, engine, region));
    }

    public void engineConnectRegions(MemorySegment engine, MemorySegment connection, MemorySegment outputLink) {
        this.context.check(intCall(engineConnectRegions, engine, connection, outputLink));
    }

    public void engineBuildGroundLod(
            MemorySegment engine,
            MemorySegment triangles,
            long triangleCount,
            MemorySegment bounds,
            MemorySegment levels,
            long levelCount,
            MemorySegment result) {
        this.context.check(
                intCall(engineBuildGroundLod, engine, triangles, triangleCount, bounds, levels, levelCount, result));
    }

    public void engineConnectGuidedRegions(
            MemorySegment engine,
            MemorySegment connection,
            MemorySegment collision,
            float radius,
            MemorySegment outputLink) {
        this.context.check(intCall(engineConnectGuidedRegions, engine, connection, collision, radius, outputLink));
    }

    public void engineSetDomainRoutes(MemorySegment engine, MemorySegment agent, MemorySegment routes) {
        this.context.check(intCall(engineSetDomainRoutes, engine, agent, routes));
    }

    public MemorySegment engineGroundDebug(MemorySegment engine, MemorySegment region, Arena arena) {
        return this.context.outputHandle(
                engineCaptureGroundDebug, "navigation engine ground debug snapshot", arena, engine, region);
    }

    public void engineGroundInfo(MemorySegment engine, MemorySegment region, MemorySegment outputInfo) {
        this.context.check(intCall(engineGetGroundInfo, engine, region, outputInfo));
    }

    public void engineNotifyChanged(MemorySegment engine, MemorySegment changedBounds) {
        this.context.check(intCall(engineNotifyChanged, engine, changedBounds));
    }

    public int engineObserveTemporaryObstacle(
            MemorySegment engine, MemorySegment observation, MemorySegment outputState) {
        int status = intCall(engineObserveTemporaryObstacle, engine, observation, outputState);
        this.context.check(status);
        return outputState.get(JAVA_INT, 0);
    }

    public void engineRemoveTemporaryObstacle(MemorySegment engine, long obstacleId) {
        this.context.check(intCall(engineRemoveTemporaryObstacle, engine, obstacleId));
    }
}

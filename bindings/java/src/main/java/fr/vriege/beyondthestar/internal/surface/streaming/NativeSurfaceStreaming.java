package fr.vriege.beyondthestar.internal.surface.streaming;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.internal.surface.NativeSurfaceCodec;
import fr.vriege.beyondthestar.navigation.engine.SurfaceNavigationConfig;
import fr.vriege.beyondthestar.navigation.world.SurfaceStreamingConfig;
import fr.vriege.beyondthestar.navigation.world.SurfaceTileLoader;
import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandles;
import java.util.Objects;

/** Surface loader ownership and policy transport. Native code owns the build and streaming logic. */
public final class NativeSurfaceStreaming {
    private NativeSurfaceStreaming() {}

    private record Binding(NativeFunctions runtime, SurfaceTileLoader loader) {}

    private static final MemorySegment LOAD = NativeCallbackOwner.stub(
            MethodHandles.lookup(),
            "load",
            int.class,
            FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS),
            MemorySegment.class,
            MemorySegment.class);

    public static MemorySegment settings(Arena arena, SurfaceStreamingConfig config) {
        Objects.requireNonNull(config);
        var result = NativeStructures.structure(arena, NativeAbi.SurfaceStreamingSettings.SIZE);
        result.set(JAVA_LONG, NativeAbi.SurfaceStreamingSettings.MAXIMUM_LOADED_TILES, config.maximumLoadedTiles());
        result.set(JAVA_LONG, NativeAbi.SurfaceStreamingSettings.MEMORY_BUDGET_BYTES, config.memoryBudgetBytes());
        var target = result.asSlice(
                NativeAbi.SurfaceStreamingSettings.TRANSITIONS, NativeAbi.TransitionGenerationSettings.SIZE);
        target.set(JAVA_INT, 0, NativeAbi.TransitionGenerationSettings.SIZE);
        target.set(JAVA_INT, 4, 1);
        var policy = config.transitions();
        target.set(JAVA_FLOAT, NativeAbi.TransitionGenerationSettings.MAXIMUM_GAP, policy.maximumGap());
        target.set(JAVA_FLOAT, NativeAbi.TransitionGenerationSettings.ENDPOINT_INSET, policy.endpointInset());
        target.set(JAVA_FLOAT, NativeAbi.TransitionGenerationSettings.BASE_TRAVERSAL_COST, policy.baseTraversalCost());
        target.set(JAVA_FLOAT, NativeAbi.TransitionGenerationSettings.COST_PER_UNIT, policy.costPerUnit());
        target.set(
                JAVA_LONG,
                NativeAbi.TransitionGenerationSettings.MAXIMUM_PROVIDER_PAIRS,
                policy.maximumProviderPairs());
        target.set(
                JAVA_LONG,
                NativeAbi.TransitionGenerationSettings.MAXIMUM_GENERATED_TRANSITIONS,
                policy.maximumGeneratedTransitions());
        target.set(JAVA_LONG, NativeAbi.TransitionGenerationSettings.ACTION, policy.action());
        target.set(JAVA_INT, NativeAbi.TransitionGenerationSettings.BIDIRECTIONAL, policy.bidirectional() ? 1 : 0);
        target.set(
                JAVA_INT,
                NativeAbi.TransitionGenerationSettings.VALIDATE_ENDPOINTS,
                policy.validateEndpoints() ? 1 : 0);
        target.set(
                JAVA_INT,
                NativeAbi.TransitionGenerationSettings.REQUIRE_MATCHING_DOMAINS,
                policy.requireMatchingDomains() ? 1 : 0);
        return result;
    }

    public static void register(
            NativeFunctions runtime,
            MemorySegment stream,
            long id,
            Bounds3 bounds,
            long estimatedBytes,
            SurfaceNavigationConfig build,
            SurfaceTileLoader loader) {
        if (id == 0 || estimatedBytes < 0) throw new IllegalArgumentException("invalid Surface tile");
        try (var owner = new NativeCallbackOwner(new Binding(runtime, Objects.requireNonNull(loader)));
                var arena = Arena.ofConfined()) {
            var settings = NativeStructures.structure(arena, NativeAbi.SurfaceTileSettings.SIZE);
            settings.set(JAVA_LONG, NativeAbi.SurfaceTileSettings.ID, id);
            NativeGeometry.writeBounds(settings, NativeAbi.SurfaceTileSettings.BOUNDS, Objects.requireNonNull(bounds));
            settings.set(JAVA_LONG, NativeAbi.SurfaceTileSettings.ESTIMATED_BYTES, estimatedBytes);
            var policy = settings.asSlice(NativeAbi.SurfaceTileSettings.BUILD, NativeAbi.Size.SURFACE_SETTINGS);
            policy.set(JAVA_INT, 0, NativeAbi.Size.SURFACE_SETTINGS);
            policy.set(JAVA_INT, 4, 1);
            NativeSurfaceCodec.writeSurfaceConfig(policy, Objects.requireNonNull(build));
            settings.set(ADDRESS, NativeAbi.SurfaceTileSettings.USER_DATA, owner.token());
            settings.set(ADDRESS, NativeAbi.SurfaceTileSettings.LOAD, LOAD);
            settings.set(ADDRESS, NativeAbi.SurfaceTileSettings.RETAIN, NativeCallbackOwner.RETAIN);
            settings.set(ADDRESS, NativeAbi.SurfaceTileSettings.RELEASE, NativeCallbackOwner.RELEASE);
            runtime.surface().surfaceStreamingRegister(stream, settings);
        }
    }

    private static int load(MemorySegment token, MemorySegment request) {
        try {
            var binding = NativeCallbackOwner.callback(token, Binding.class);
            var geometry = binding.loader().load();
            if (geometry != null)
                try (var arena = Arena.ofConfined()) {
                    binding.runtime()
                            .surface()
                            .surfaceLoadComplete(
                                    request, NativeGeometry.writeTriangles(arena, geometry), geometry.triangleCount());
                }
            return 0;
        } catch (Throwable failure) {
            return NativeCallbackOwner.failed(token, failure);
        }
    }
}

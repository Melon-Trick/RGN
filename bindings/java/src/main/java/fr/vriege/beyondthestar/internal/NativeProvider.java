package fr.vriege.beyondthestar.internal;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.navigation.providers.ProviderRequest;
import fr.vriege.beyondthestar.navigation.providers.ProviderSetup;
import fr.vriege.beyondthestar.navigation.providers.ProviderStrategy;
import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;
import java.lang.invoke.MethodHandles;
import java.nio.charset.StandardCharsets;
import java.util.Objects;
import java.util.function.LongSupplier;

/** Host provider bridge sharing descriptor validation and the retained callback protocol. */
public final class NativeProvider {
    private record Callbacks(ProviderStrategy strategy, LongSupplier revision) {}

    private static final MemorySegment PLAN = NativeCallbackOwner.stub(
            MethodHandles.lookup(),
            "plan",
            int.class,
            FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS),
            MemorySegment.class,
            MemorySegment.class);
    private static final MemorySegment REVISION = NativeCallbackOwner.stub(
            MethodHandles.lookup(),
            "revision",
            int.class,
            FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS),
            MemorySegment.class,
            MemorySegment.class);

    private NativeProvider() {}

    public static MemorySegment create(NativeFunctions functions, ProviderSetup setup) {
        var callbacks = new Callbacks(setup.strategy(), setup.revision());
        byte[] name = setup.name().getBytes(StandardCharsets.UTF_8);
        if (name.length == 0 || name.length > 1024 || setup.domain() == 0)
            throw new IllegalArgumentException("provider requires a name and nonzero domain");
        try (var owner = new NativeCallbackOwner(callbacks);
                Arena arena = Arena.ofConfined()) {
            var descriptor = NativeMemory.structure(arena, NativeAbi.PluginProviderDescriptor.SIZE);
            var text = arena.allocate(name.length);
            text.copyFrom(MemorySegment.ofArray(name));
            descriptor.set(ADDRESS, NativeAbi.PluginProviderDescriptor.NAME, text);
            descriptor.set(JAVA_LONG, NativeAbi.PluginProviderDescriptor.NAME + Long.BYTES, name.length);
            descriptor.set(JAVA_LONG, NativeAbi.PluginProviderDescriptor.DOMAIN, setup.domain());
            NativeMemory.writeBounds(descriptor, NativeAbi.PluginProviderDescriptor.BOUNDS, setup.bounds());
            descriptor.set(ADDRESS, NativeAbi.PluginProviderDescriptor.USER_DATA, owner.token());
            descriptor.set(ADDRESS, NativeAbi.PluginProviderDescriptor.PLAN, PLAN);
            descriptor.set(ADDRESS, NativeAbi.PluginProviderDescriptor.CHECKED_REVISION, REVISION);
            NativeQueryCapabilities.write(
                    descriptor.asSlice(
                            NativeAbi.PluginProviderDescriptor.QUERY_CAPABILITIES, NativeAbi.QueryCapabilities.SIZE),
                    setup.capabilities());
            var settings = NativeMemory.structure(arena, NativeAbi.ProviderSettings.SIZE);
            settings.set(ADDRESS, NativeAbi.ProviderSettings.DESCRIPTOR, descriptor);
            settings.set(ADDRESS, NativeAbi.ProviderSettings.USER_DATA, owner.token());
            settings.set(ADDRESS, NativeAbi.ProviderSettings.RETAIN, NativeCallbackOwner.RETAIN);
            settings.set(ADDRESS, NativeAbi.ProviderSettings.RELEASE, NativeCallbackOwner.RELEASE);
            return functions.providerCreate(settings, arena);
        }
    }

    @SuppressWarnings("restricted")
    private static int revision(MemorySegment token, MemorySegment output) {
        try {
            output.reinterpret(Long.BYTES)
                    .set(
                            JAVA_LONG,
                            0,
                            NativeCallbackOwner.callback(token, Callbacks.class)
                                    .revision()
                                    .getAsLong());
            return 0;
        } catch (Throwable failure) {
            return NativeCallbackOwner.failed(token, failure);
        }
    }

    @SuppressWarnings("restricted")
    private static MethodHandle function(MemorySegment pointer, FunctionDescriptor signature) {
        return Linker.nativeLinker().downcallHandle(pointer, signature);
    }

    private static boolean cancelled(MethodHandle check, MemorySegment context) {
        try {
            return (int) check.invokeExact(context) != 0;
        } catch (Throwable failure) {
            throw new IllegalStateException("provider cancellation control failed", failure);
        }
    }

    @SuppressWarnings("restricted")
    private static int plan(MemorySegment token, MemorySegment input) {
        try (Arena arena = Arena.ofConfined()) {
            var call = input.reinterpret(NativeAbi.PluginPathRequest.SIZE);
            var configuration = call.get(ADDRESS, NativeAbi.PluginPathRequest.CONFIGURATION)
                    .reinterpret(NativeAbi.PluginQueryConfiguration.SIZE);
            var control = call.asSlice(NativeAbi.PluginPathRequest.CONTROL, NativeAbi.PluginQueryControl.SIZE);
            var cancel = function(
                    control.get(ADDRESS, NativeAbi.PluginQueryControl.CANCELLED),
                    FunctionDescriptor.of(JAVA_INT, ADDRESS));
            var context = control.get(ADDRESS, NativeAbi.PluginQueryControl.CONTEXT);
            try (var request = new ProviderRequest(
                    NativeMemory.readPathQuery(configuration, NativeAbi.PluginQueryConfiguration.PATH),
                    configuration.get(JAVA_FLOAT, NativeAbi.PluginQueryConfiguration.SLOPE_WEIGHT),
                    configuration.get(JAVA_FLOAT, NativeAbi.PluginQueryConfiguration.ACTION_WEIGHT),
                    configuration.get(JAVA_LONG, NativeAbi.PluginQueryConfiguration.ATTACHED_FEATURES),
                    control.get(JAVA_LONG, NativeAbi.PluginQueryControl.REMAINING_TIME_NANOSECONDS),
                    () -> cancelled(cancel, context))) {
                var result = Objects.requireNonNull(
                        NativeCallbackOwner.callback(token, Callbacks.class)
                                .strategy()
                                .findPath(request),
                        "provider result");
                if (result.status().ordinal() > 1) return result.status().ordinal();
                var writer = call.asSlice(NativeAbi.PluginPathRequest.WRITER, NativeAbi.PluginPathWriter.SIZE);
                var writerContext = writer.get(ADDRESS, NativeAbi.PluginPathWriter.CONTEXT);
                var append = function(
                        writer.get(ADDRESS, NativeAbi.PluginPathWriter.APPEND),
                        FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));
                var summary = function(
                        writer.get(ADDRESS, NativeAbi.PluginPathWriter.SET_SUMMARY),
                        FunctionDescriptor.ofVoid(ADDRESS, ADDRESS));
                var point = arena.allocate(NativeAbi.Size.PATH_POINT, Float.BYTES);
                for (var value : result.points()) {
                    NativeMemory.writeVec3(point, NativeAbi.PathPoint.POSITION, value.position());
                    NativeMemory.writeVec3(point, NativeAbi.PathPoint.DIRECTION, value.direction());
                    NativeMemory.writeVec3(point, NativeAbi.PathPoint.FACING_DIRECTION, value.facingDirection());
                    point.set(JAVA_FLOAT, NativeAbi.PathPoint.CLEARANCE, value.clearance());
                    point.set(JAVA_FLOAT, NativeAbi.PathPoint.RECOMMENDED_SPEED, value.recommendedSpeed());
                    if ((int) append.invokeExact(writerContext, point) != 0)
                        throw new IllegalArgumentException("native provider writer rejected a point");
                }
                var stats = arena.allocate(NativeAbi.PluginPathSummary.SIZE, Long.BYTES);
                stats.set(JAVA_FLOAT, NativeAbi.PluginPathSummary.COST, result.cost());
                stats.set(JAVA_LONG, NativeAbi.PluginPathSummary.EXPANDED_NODES, result.expandedNodes());
                stats.set(JAVA_LONG, NativeAbi.PluginPathSummary.LINE_OF_SIGHT_CHECKS, result.lineOfSightChecks());
                stats.set(JAVA_FLOAT, NativeAbi.PluginPathSummary.MINIMUM_CLEARANCE, result.minimumClearance());
                summary.invokeExact(writerContext, stats);
                return result.status().ordinal();
            }
        } catch (Throwable failure) {
            NativeCallbackOwner.failed(token, failure);
            return 3;
        }
    }
}

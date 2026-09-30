package fr.vriege.beyondthestar.internal.query.path;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.internal.query.NativeQueryCodec;
import fr.vriege.beyondthestar.internal.query.services.NativeQueryServices;
import fr.vriege.beyondthestar.internal.world.volume.NativeVolumeView;
import fr.vriege.beyondthestar.navigation.providers.ProviderRequest;
import fr.vriege.beyondthestar.navigation.providers.ProviderStrategy;
import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;
import java.lang.invoke.MethodHandles;
import java.util.Objects;

/** Shared planner/provider query and point-writer callback protocol. */
public final class NativePathCallback {
    public interface Callbacks {
        ProviderStrategy strategy();

        NativeFunctions functions();
    }

    public record PlannerCallbacks(ProviderStrategy strategy, NativeFunctions functions) implements Callbacks {}

    public static final MemorySegment PLAN = NativeCallbackOwner.stub(
            MethodHandles.lookup(),
            "plan",
            int.class,
            FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS),
            MemorySegment.class,
            MemorySegment.class);

    private NativePathCallback() {}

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
                    NativeQueryCodec.readPathQuery(configuration, NativeAbi.PluginQueryConfiguration.PATH),
                    configuration.get(JAVA_FLOAT, NativeAbi.PluginQueryConfiguration.SLOPE_WEIGHT),
                    configuration.get(JAVA_FLOAT, NativeAbi.PluginQueryConfiguration.ACTION_WEIGHT),
                    configuration.get(JAVA_LONG, NativeAbi.PluginQueryConfiguration.ATTACHED_FEATURES),
                    control.get(JAVA_LONG, NativeAbi.PluginQueryControl.REMAINING_TIME_NANOSECONDS),
                    () -> cancelled(cancel, context),
                    guard -> NativeVolumeView.optional(call.get(ADDRESS, NativeAbi.PluginPathRequest.VOLUME), guard),
                    guard -> NativeQueryServices.optional(
                            call.get(ADDRESS, NativeAbi.PluginPathRequest.SERVICES), guard))) {
                var callbacks = NativeCallbackOwner.callback(token, Callbacks.class);
                request.attachResultWriter(path -> path.writeHostResult(callbacks.functions(), input));
                var result = Objects.requireNonNull(callbacks.strategy().findPath(request), "provider result");
                if (request.isCompleteResult(result)) return result.status().ordinal();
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
                    NativeGeometry.writeVec3(point, NativeAbi.PathPoint.POSITION, value.position());
                    NativeGeometry.writeVec3(point, NativeAbi.PathPoint.DIRECTION, value.direction());
                    NativeGeometry.writeVec3(point, NativeAbi.PathPoint.FACING_DIRECTION, value.facingDirection());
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

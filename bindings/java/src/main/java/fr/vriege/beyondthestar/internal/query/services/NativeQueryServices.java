package fr.vriege.beyondthestar.internal.query.services;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.internal.query.policy.NativeQueryPolicyMemory;
import fr.vriege.beyondthestar.navigation.query.QueryFeature;
import fr.vriege.beyondthestar.navigation.query.QueryPolicyContext;
import fr.vriege.beyondthestar.navigation.query.QueryServices;
import fr.vriege.beyondthestar.navigation.query.VoxelPolicyOperation;
import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;
import java.util.Optional;
import java.util.Set;

/** Scoped reverse calls into attached native query policies. */
public final class NativeQueryServices implements QueryServices {
    private static final Set<QueryFeature> SUPPORTED = Set.of(
            QueryFeature.GENERIC_POLICY,
            QueryFeature.HEURISTIC_CALLBACK,
            QueryFeature.TRAVERSAL_COST_CALLBACK,
            QueryFeature.FILTER_CALLBACK,
            QueryFeature.OBSERVATION);
    private final Runnable guard;
    private final MemorySegment context;
    private final Set<QueryFeature> available;
    private final MethodHandle policy, voxel, expanded;

    @SuppressWarnings("restricted")
    private NativeQueryServices(MemorySegment pointer, Runnable guard) {
        this.guard = guard;
        var view = pointer.reinterpret(NativeAbi.PluginQueryServices.SIZE);
        context = view.get(ADDRESS, NativeAbi.PluginQueryServices.CONTEXT);
        available = Set.copyOf(NativeQueryCapabilities.decode(
                QueryFeature.class, view.get(JAVA_LONG, NativeAbi.PluginQueryServices.AVAILABLE_FEATURES)));
        var linker = Linker.nativeLinker();
        policy = linker.downcallHandle(
                view.get(ADDRESS, NativeAbi.PluginQueryServices.EVALUATE_POLICY),
                FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS));
        voxel = linker.downcallHandle(
                view.get(ADDRESS, NativeAbi.PluginQueryServices.EVALUATE_VOXEL),
                FunctionDescriptor.of(
                        JAVA_INT, ADDRESS, JAVA_INT, NativeGeometry.INT3, NativeGeometry.INT3, JAVA_FLOAT, ADDRESS));
        expanded = linker.downcallHandle(
                view.get(ADDRESS, NativeAbi.PluginQueryServices.EXPANDED),
                FunctionDescriptor.of(JAVA_INT, ADDRESS, NativeGeometry.INT3, JAVA_FLOAT));
    }

    public static Optional<QueryServices> optional(MemorySegment pointer, Runnable guard) {
        return NativeHandles.optionalView(pointer, guard, NativeQueryServices::new);
    }

    public static long mask(Set<QueryFeature> features) {
        if (!SUPPORTED.containsAll(features))
            throw new IllegalArgumentException("unsupported query service declaration");
        return NativeQueryCapabilities.mask(features);
    }

    private static void check(int status) {
        if (status != 0) throw new IllegalArgumentException("native query service rejected invocation: " + status);
    }

    @Override
    public Set<QueryFeature> availableFeatures() {
        guard.run();
        return available;
    }

    @Override
    public float evaluate(QueryPolicyContext value) {
        guard.run();
        try (Arena arena = Arena.ofConfined()) {
            var input = NativeStructures.structure(arena, NativeAbi.QueryPolicyContext.SIZE);
            NativeQueryPolicyMemory.write(input, value);
            var output = arena.allocate(JAVA_FLOAT);
            check((int) policy.invokeExact(context, input, output));
            return output.get(JAVA_FLOAT, 0);
        } catch (Throwable failure) {
            throw new IllegalStateException("spatial policy service failed", failure);
        }
    }

    @Override
    public float evaluateVoxel(
            VoxelPolicyOperation operation, VoxelCoordinate from, VoxelCoordinate to, float defaultValue) {
        guard.run();
        try (Arena arena = Arena.ofConfined()) {
            var output = arena.allocate(JAVA_FLOAT);
            check((int) voxel.invokeExact(
                    context,
                    operation.ordinal(),
                    NativeGeometry.writeVoxelCoordinate(arena, from),
                    NativeGeometry.writeVoxelCoordinate(arena, to),
                    defaultValue,
                    output));
            return output.get(JAVA_FLOAT, 0);
        } catch (Throwable failure) {
            throw new IllegalStateException("voxel policy service failed", failure);
        }
    }

    @Override
    public void expanded(VoxelCoordinate coordinate, float cost) {
        guard.run();
        try (Arena arena = Arena.ofConfined()) {
            check((int) expanded.invokeExact(context, NativeGeometry.writeVoxelCoordinate(arena, coordinate), cost));
        } catch (Throwable failure) {
            throw new IllegalStateException("observer service failed", failure);
        }
    }
}

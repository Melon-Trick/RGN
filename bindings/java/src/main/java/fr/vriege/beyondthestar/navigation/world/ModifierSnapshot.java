package fr.vriege.beyondthestar.navigation.world;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.internal.planning.modifiers.NativeModifiers;
import fr.vriege.beyondthestar.navigation.query.QueryPolicyOperation;
import fr.vriege.beyondthestar.navigation.query.RetainedQueryPolicy;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.Set;

/** Immutable spatial generation. Policies retain it after this owner closes. */
@SuppressWarnings("exports")
public final class ModifierSnapshot extends NativeResource {
    /** Infrastructure owner.
     * @param runtime library
     * @param handle snapshot
     * @hidden */
    public ModifierSnapshot(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().modifiers().modifierSnapshotDestroy(value);
    }
    /** Snapshot counters.
     * @param revision captured revision
     * @param count region count */
    public record Info(long revision, long count) {}
    /** Combined native semantics at a point.
     * @param usageFlags combined bits
     * @param costMultiplier maximum enabled cost */
    public record Sample(int usageFlags, float costMultiplier) {}
    /** Captured counters.
     * @return counters */
    public Info info() {
        try (var arena = Arena.ofConfined()) {
            var out = NativeStructures.structure(arena, NativeAbi.ModifierSnapshotInfo.SIZE);
            nativeFunctions().modifiers().modifierSnapshotInfo(handle(), out);
            return new Info(
                    out.get(JAVA_LONG, NativeAbi.ModifierSnapshotInfo.REVISION),
                    out.get(JAVA_LONG, NativeAbi.ModifierSnapshotInfo.COUNT));
        }
    }
    /** Copies a region.
     * @param index region index
     * @return region */
    public ModifierVolume volume(long index) {
        try (var arena = Arena.ofConfined()) {
            var out = NativeStructures.structure(arena, NativeAbi.ModifierVolume.SIZE);
            nativeFunctions().modifiers().modifierSnapshotVolume(handle(), index, out);
            return NativeModifiers.read(out);
        }
    }
    /** Copies all regions from this generation.
     * @return regions */
    public List<ModifierVolume> volumes() {
        int count = Math.toIntExact(info().count());
        var values = new ArrayList<ModifierVolume>(count);
        for (int i = 0; i < count; i++) values.add(volume(i));
        return List.copyOf(values);
    }
    /** Samples a finite provider-frame position.
     * @param point position
     * @return semantics */
    public Sample sample(Vec3 point) {
        try (var arena = Arena.ofConfined()) {
            var p = arena.allocate(NativeAbi.Size.VEC3, JAVA_FLOAT.byteAlignment());
            NativeGeometry.writeVec3(p, 0, point);
            var usage = arena.allocate(JAVA_INT);
            var cost = arena.allocate(JAVA_FLOAT);
            nativeFunctions().modifiers().modifierSnapshotSample(handle(), p, usage, cost);
            return new Sample(usage.get(JAVA_INT, 0), cost.get(JAVA_FLOAT, 0));
        }
    }
    /** Retains a native filter/cost policy with unrestricted usage.
     * @return policy */
    public RetainedQueryPolicy policy() {
        return policy(UsagePolicy.defaults());
    }
    /** Retains a native filter/cost policy. Destination sampling uses the provider frame.
     * @param usage required/permitted/blocked flags
     * @return policy */
    public RetainedQueryPolicy policy(UsagePolicy usage) {
        return NativeHandles.create(
                arena -> nativeFunctions()
                        .modifiers()
                        .modifierSnapshotPolicy(handle(), NativeModifiers.usage(arena, usage), arena),
                value -> new RetainedQueryPolicy(
                        nativeFunctions(),
                        value,
                        Set.of(QueryPolicyOperation.FILTER, QueryPolicyOperation.TRAVERSAL_COST)),
                nativeFunctions().policy()::queryPolicyDestroy);
    }
}

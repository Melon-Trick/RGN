package fr.vriege.beyondthestar.internal.planning.modifiers;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.world.ModifierVolume;
import fr.vriege.beyondthestar.navigation.world.UsagePolicy;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

/** Native semantic-region value transport. */
public final class NativeModifiers {
    private NativeModifiers() {}

    public static MemorySegment write(Arena arena, ModifierVolume value) {
        var out = NativeStructures.structure(arena, NativeAbi.ModifierVolume.SIZE);
        out.set(JAVA_LONG, NativeAbi.ModifierVolume.ID, value.id());
        NativeGeometry.writeBounds(out, NativeAbi.ModifierVolume.BOUNDS, value.bounds());
        out.set(JAVA_FLOAT, NativeAbi.ModifierVolume.COST_MULTIPLIER, value.costMultiplier());
        out.set(JAVA_INT, NativeAbi.ModifierVolume.USAGE_FLAGS, value.usageFlags());
        out.set(JAVA_INT, NativeAbi.ModifierVolume.ENABLED, value.enabled() ? 1 : 0);
        return out;
    }

    public static ModifierVolume read(MemorySegment value) {
        return new ModifierVolume(
                value.get(JAVA_LONG, NativeAbi.ModifierVolume.ID),
                NativeGeometry.readBounds(value, NativeAbi.ModifierVolume.BOUNDS),
                value.get(JAVA_FLOAT, NativeAbi.ModifierVolume.COST_MULTIPLIER),
                value.get(JAVA_INT, NativeAbi.ModifierVolume.USAGE_FLAGS),
                value.get(JAVA_INT, NativeAbi.ModifierVolume.ENABLED) != 0);
    }

    public static MemorySegment usage(Arena arena, UsagePolicy value) {
        var out = NativeStructures.structure(arena, NativeAbi.UsagePolicy.SIZE);
        out.set(JAVA_INT, NativeAbi.UsagePolicy.ALLOWED, value.allowed());
        out.set(JAVA_INT, NativeAbi.UsagePolicy.REQUIRED, value.required());
        out.set(JAVA_INT, NativeAbi.UsagePolicy.BLOCKED, value.blocked());
        return out;
    }
}

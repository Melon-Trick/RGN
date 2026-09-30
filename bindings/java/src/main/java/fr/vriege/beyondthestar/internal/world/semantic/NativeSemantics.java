package fr.vriege.beyondthestar.internal.world.semantic;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.world.SemanticArea;
import fr.vriege.beyondthestar.navigation.world.SemanticKind;
import fr.vriege.beyondthestar.navigation.world.SemanticPolicyConfig;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

/** Single codec for semantic metadata and captures. */
public final class NativeSemantics {
    private NativeSemantics() {}

    public static MemorySegment write(Arena arena, SemanticArea value) {
        var out = NativeStructures.structure(arena, NativeAbi.SemanticArea.SIZE);
        out.set(JAVA_LONG, NativeAbi.SemanticArea.ID, value.id());
        NativeGeometry.writeBounds(out, NativeAbi.SemanticArea.BOUNDS, value.bounds());
        out.set(JAVA_LONG, NativeAbi.SemanticArea.ACTION, value.action());
        out.set(JAVA_LONG, NativeAbi.SemanticArea.USER_DATA, value.userData());
        out.set(JAVA_INT, NativeAbi.SemanticArea.SEMANTIC, value.semantic().ordinal());
        out.set(JAVA_FLOAT, NativeAbi.SemanticArea.TRAVERSAL_COST_MULTIPLIER, value.traversalCostMultiplier());
        out.set(JAVA_INT, NativeAbi.SemanticArea.PRIORITY, value.priority());
        out.set(JAVA_INT, NativeAbi.SemanticArea.BLOCKED, value.blocked() ? 1 : 0);
        return out;
    }

    public static SemanticArea read(MemorySegment value) {
        return new SemanticArea(
                value.get(JAVA_LONG, NativeAbi.SemanticArea.ID),
                NativeGeometry.readBounds(value, NativeAbi.SemanticArea.BOUNDS),
                SemanticKind.values()[value.get(JAVA_INT, NativeAbi.SemanticArea.SEMANTIC)],
                value.get(JAVA_LONG, NativeAbi.SemanticArea.ACTION),
                value.get(JAVA_FLOAT, NativeAbi.SemanticArea.TRAVERSAL_COST_MULTIPLIER),
                value.get(JAVA_INT, NativeAbi.SemanticArea.PRIORITY),
                value.get(JAVA_INT, NativeAbi.SemanticArea.BLOCKED) != 0,
                value.get(JAVA_LONG, NativeAbi.SemanticArea.USER_DATA));
    }

    public static MemorySegment policy(Arena arena, SemanticPolicyConfig value) {
        var out = NativeStructures.structure(arena, NativeAbi.SemanticPolicySettings.SIZE);
        out.set(JAVA_INT, NativeAbi.SemanticPolicySettings.ALLOWED_SEMANTICS_MASK, value.allowedSemanticsMask());
        out.set(JAVA_INT, NativeAbi.SemanticPolicySettings.ALLOW_BLOCKED_AREAS, value.allowBlockedAreas() ? 1 : 0);
        return out;
    }
}

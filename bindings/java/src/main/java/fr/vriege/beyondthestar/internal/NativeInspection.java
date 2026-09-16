package fr.vriege.beyondthestar.internal;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.inspection.InspectionConfig;
import fr.vriege.beyondthestar.navigation.inspection.InspectionLayer;
import fr.vriege.beyondthestar.navigation.inspection.InspectionPrimitive;
import fr.vriege.beyondthestar.navigation.inspection.NavigationInspection;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.EnumSet;
import java.util.List;
import java.util.Set;
import java.util.function.BiFunction;

/** Shared snapshot ownership and marshalling; no domain-specific geometry generation. */
public final class NativeInspection {
    private static final InspectionPrimitive.Kind[] KINDS = InspectionPrimitive.Kind.values();
    private static final InspectionLayer[] LAYERS = InspectionLayer.values();

    private NativeInspection() {}

    public static NavigationInspection capture(
            NativeFunctions functions,
            InspectionConfig config,
            BiFunction<MemorySegment, Arena, MemorySegment> capture) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment request = NativeMemory.structure(arena, NativeAbi.InspectionSettings.SIZE);
            int mask = config.layers().stream().mapToInt(InspectionLayer::mask).reduce(0, (a, b) -> a | b);
            request.set(JAVA_INT, NativeAbi.InspectionSettings.LAYERS, mask);
            request.set(JAVA_LONG, NativeAbi.InspectionSettings.MAXIMUM_PRIMITIVES, config.maximumPrimitives());
            request.set(JAVA_LONG, NativeAbi.InspectionSettings.MAXIMUM_WORK_ITEMS, config.maximumWorkItems());
            request.set(JAVA_LONG, NativeAbi.InspectionSettings.MAXIMUM_SCRATCH_BYTES, config.maximumScratchBytes());
            MemorySegment snapshot = capture.apply(request, arena);
            try {
                return read(functions, snapshot, arena, config.maximumPrimitives());
            } finally {
                functions.inspectionDestroy(snapshot);
            }
        }
    }

    private static NavigationInspection read(
            NativeFunctions functions, MemorySegment snapshot, Arena arena, int maximum) {
        MemorySegment info = NativeMemory.structure(arena, NativeAbi.InspectionInfo.SIZE);
        functions.inspectionInfo(snapshot, info);
        int count = Math.toIntExact(info.get(JAVA_LONG, NativeAbi.InspectionInfo.PRIMITIVE_COUNT));
        if (count < 0 || count > maximum) throw new IllegalStateException("native inspection budget");
        List<InspectionPrimitive> primitives = new ArrayList<>(count);
        MemorySegment data = NativeMemory.structure(arena, NativeAbi.InspectionPrimitive.SIZE);
        for (int index = 0; index < count; ++index) {
            functions.inspectionPrimitive(snapshot, index, data);
            InspectionPrimitive.Kind kind = KINDS[data.get(JAVA_INT, NativeAbi.InspectionPrimitive.KIND)];
            int vertices = kind == InspectionPrimitive.Kind.BOX ? 8 : kind.ordinal() + 1;
            List<Vec3> points = new ArrayList<>(vertices);
            for (int i = 0; i < vertices; ++i)
                points.add(NativeMemory.readVec3(
                        data, NativeAbi.InspectionPrimitive.POINTS + (long) i * NativeAbi.Size.VEC3));
            InspectionLayer layer = layer(data.get(JAVA_INT, NativeAbi.InspectionPrimitive.LAYER));
            primitives.add(new InspectionPrimitive(
                    kind,
                    layer,
                    data.get(JAVA_LONG, NativeAbi.InspectionPrimitive.REFERENCE),
                    data.get(JAVA_LONG, NativeAbi.InspectionPrimitive.SOURCE),
                    Integer.toUnsignedLong(data.get(JAVA_INT, NativeAbi.InspectionPrimitive.REGION)),
                    points));
        }
        return new NavigationInspection(
                NavigationInspection.Status.values()[info.get(JAVA_INT, NativeAbi.InspectionInfo.STATUS)],
                info.get(JAVA_LONG, NativeAbi.InspectionInfo.DOMAIN),
                info.get(JAVA_LONG, NativeAbi.InspectionInfo.SOURCE),
                info.get(JAVA_LONG, NativeAbi.InspectionInfo.REVISION),
                info.get(JAVA_LONG, NativeAbi.InspectionInfo.REFERENCE_FRAME),
                info.get(JAVA_LONG, NativeAbi.InspectionInfo.FRAME_REVISION),
                layers(info.get(JAVA_INT, NativeAbi.InspectionInfo.SUPPORTED_LAYERS)),
                layers(info.get(JAVA_INT, NativeAbi.InspectionInfo.AVAILABLE_LAYERS)),
                layers(info.get(JAVA_INT, NativeAbi.InspectionInfo.TRUNCATED_LAYERS)),
                primitives,
                info.get(JAVA_LONG, NativeAbi.InspectionInfo.WORK_ITEMS));
    }

    private static Set<InspectionLayer> layers(int mask) {
        EnumSet<InspectionLayer> result = EnumSet.noneOf(InspectionLayer.class);
        for (InspectionLayer layer : LAYERS) if ((mask & layer.mask()) != 0) result.add(layer);
        return result;
    }

    private static InspectionLayer layer(int mask) {
        for (InspectionLayer layer : LAYERS) if (mask == layer.mask()) return layer;
        throw new IllegalStateException("invalid native primitive layer: " + mask);
    }
}

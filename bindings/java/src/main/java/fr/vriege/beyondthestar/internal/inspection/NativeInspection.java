package fr.vriege.beyondthestar.internal.inspection;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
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
            MemorySegment request = NativeStructures.structure(arena, NativeAbi.InspectionSettings.SIZE);
            int mask = config.layers().stream().mapToInt(InspectionLayer::mask).reduce(0, (a, b) -> a | b);
            request.set(JAVA_INT, NativeAbi.InspectionSettings.LAYERS, mask);
            request.set(JAVA_LONG, NativeAbi.InspectionSettings.MAXIMUM_PRIMITIVES, config.maximumPrimitives());
            request.set(JAVA_LONG, NativeAbi.InspectionSettings.MAXIMUM_WORK_ITEMS, config.maximumWorkItems());
            request.set(JAVA_LONG, NativeAbi.InspectionSettings.MAXIMUM_SCRATCH_BYTES, config.maximumScratchBytes());
            MemorySegment snapshot = capture.apply(request, arena);
            try {
                return read(functions, snapshot, arena, config.maximumPrimitives());
            } finally {
                functions.inspection().inspectionDestroy(snapshot);
            }
        }
    }

    private static NavigationInspection read(
            NativeFunctions functions, MemorySegment snapshot, Arena arena, int maximum) {
        MemorySegment info = NativeStructures.structure(arena, NativeAbi.InspectionInfo.SIZE);
        functions.inspection().inspectionInfo(snapshot, info);
        int count = Math.toIntExact(info.get(JAVA_LONG, NativeAbi.InspectionInfo.PRIMITIVE_COUNT));
        if (count < 0 || count > maximum) throw new IllegalStateException("native inspection budget");
        List<InspectionPrimitive> primitives = new ArrayList<>(count);
        MemorySegment data = NativeStructures.structure(arena, NativeAbi.InspectionPrimitive.SIZE);
        for (int index = 0; index < count; ++index) {
            functions.inspection().inspectionPrimitive(snapshot, index, data);
            InspectionPrimitive.Kind kind = KINDS[data.get(JAVA_INT, NativeAbi.InspectionPrimitive.KIND)];
            int vertices = kind == InspectionPrimitive.Kind.BOX ? 8 : kind.ordinal() + 1;
            List<Vec3> points = new ArrayList<>(vertices);
            for (int i = 0; i < vertices; ++i)
                points.add(NativeGeometry.readVec3(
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

    private static int mask(Set<InspectionLayer> layers) {
        return layers.stream().mapToInt(InspectionLayer::mask).reduce(0, (a, b) -> a | b);
    }

    public static InspectionConfig request(MemorySegment request) {
        return new InspectionConfig(
                layers(request.get(JAVA_INT, NativeAbi.InspectionSettings.LAYERS)),
                Math.toIntExact(request.get(JAVA_LONG, NativeAbi.InspectionSettings.MAXIMUM_PRIMITIVES)),
                request.get(JAVA_LONG, NativeAbi.InspectionSettings.MAXIMUM_WORK_ITEMS),
                request.get(JAVA_LONG, NativeAbi.InspectionSettings.MAXIMUM_SCRATCH_BYTES));
    }

    public static MemorySegment create(NativeFunctions runtime, NavigationInspection value, Arena arena) {
        var info = NativeStructures.structure(arena, NativeAbi.InspectionInfo.SIZE);
        info.set(JAVA_INT, NativeAbi.InspectionInfo.STATUS, value.status().ordinal());
        info.set(JAVA_INT, NativeAbi.InspectionInfo.SUPPORTED_LAYERS, mask(value.supported()));
        info.set(JAVA_INT, NativeAbi.InspectionInfo.AVAILABLE_LAYERS, mask(value.available()));
        info.set(JAVA_INT, NativeAbi.InspectionInfo.TRUNCATED_LAYERS, mask(value.truncated()));
        info.set(JAVA_LONG, NativeAbi.InspectionInfo.DOMAIN, value.domain());
        info.set(JAVA_LONG, NativeAbi.InspectionInfo.SOURCE, value.source());
        info.set(JAVA_LONG, NativeAbi.InspectionInfo.REVISION, value.revision());
        info.set(JAVA_LONG, NativeAbi.InspectionInfo.REFERENCE_FRAME, value.referenceFrame());
        info.set(JAVA_LONG, NativeAbi.InspectionInfo.FRAME_REVISION, value.frameRevision());
        info.set(
                JAVA_LONG,
                NativeAbi.InspectionInfo.PRIMITIVE_COUNT,
                value.primitives().size());
        info.set(JAVA_LONG, NativeAbi.InspectionInfo.WORK_ITEMS, value.workItems());
        var primitives = arena.allocate((long) value.primitives().size() * NativeAbi.InspectionPrimitive.SIZE, 8);
        for (int i = 0; i < value.primitives().size(); ++i) {
            var p = value.primitives().get(i);
            var data = primitives.asSlice(
                    (long) i * NativeAbi.InspectionPrimitive.SIZE, NativeAbi.InspectionPrimitive.SIZE);
            data.set(JAVA_INT, 0, NativeAbi.InspectionPrimitive.SIZE);
            data.set(JAVA_INT, 4, 1);
            data.set(JAVA_INT, NativeAbi.InspectionPrimitive.KIND, p.kind().ordinal());
            data.set(JAVA_INT, NativeAbi.InspectionPrimitive.LAYER, p.layer().mask());
            data.set(JAVA_LONG, NativeAbi.InspectionPrimitive.REFERENCE, p.reference());
            data.set(JAVA_LONG, NativeAbi.InspectionPrimitive.SOURCE, p.source());
            data.set(JAVA_INT, NativeAbi.InspectionPrimitive.REGION, (int) p.region());
            for (int v = 0; v < p.points().size(); ++v)
                NativeGeometry.writeVec3(
                        data,
                        NativeAbi.InspectionPrimitive.POINTS + (long) v * NativeAbi.Size.VEC3,
                        p.points().get(v));
        }
        return runtime.inspection()
                .inspectionCreate(info, primitives, value.primitives().size(), arena);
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

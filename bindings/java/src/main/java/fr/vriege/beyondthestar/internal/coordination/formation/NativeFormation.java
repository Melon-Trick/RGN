package fr.vriege.beyondthestar.internal.coordination.formation;

import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.NavigationTransform;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.coordination.FormationAssignment;
import fr.vriege.beyondthestar.navigation.coordination.FormationConfig;
import fr.vriege.beyondthestar.navigation.coordination.FormationInfo;
import fr.vriege.beyondthestar.navigation.coordination.FormationLayout;
import fr.vriege.beyondthestar.navigation.coordination.FormationShape;
import fr.vriege.beyondthestar.navigation.coordination.FormationSlot;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;

/** Shared formation codecs; algorithms remain native. */
public final class NativeFormation {
    private NativeFormation() {}

    public static FormationLayout layout(
            NativeFunctions functions, FormationConfig config, NavigationTransform frame, int count, float radius) {
        if (count <= 0
                || count > config.maximumAgents()
                || count > config.maximumSlots()
                || !Float.isFinite(radius)
                || radius < 0) throw new IllegalArgumentException("invalid formation layout dimensions");
        try (var arena = Arena.ofConfined()) {
            var info = NativeStructures.structure(arena, NativeAbi.FormationLayoutInfo.SIZE);
            var slots = arena.allocate(Math.multiplyExact((long) count, NativeAbi.FormationSlot.SIZE), 8);
            functions
                    .formation()
                    .formationLayout(
                            writeSettings(arena, config),
                            NativeGeometry.writeTransform(arena, frame),
                            count,
                            radius,
                            info,
                            slots,
                            count);
            long size = info.get(JAVA_LONG, NativeAbi.FormationLayoutInfo.SLOT_COUNT);
            if (size < 0 || size > count) throw new IllegalStateException("invalid native layout size");
            var targets = new ArrayList<FormationSlot>(Math.toIntExact(size));
            for (long i = 0; i < size; ++i) {
                long offset = i * NativeAbi.FormationSlot.SIZE;
                targets.add(new FormationSlot(
                        slots.get(JAVA_LONG, offset + NativeAbi.FormationSlot.ID),
                        NativeGeometry.readVec3(slots, offset + NativeAbi.FormationSlot.POSITION),
                        slots.get(JAVA_FLOAT, offset + NativeAbi.FormationSlot.CLEARANCE)));
            }
            return new FormationLayout(
                    PathResultStatus.values()[info.get(JAVA_INT, NativeAbi.FormationLayoutInfo.STATUS)],
                    FormationShape.fromNative(info.get(JAVA_INT, NativeAbi.FormationLayoutInfo.SHAPE)),
                    info.get(JAVA_LONG, NativeAbi.FormationLayoutInfo.COLUMNS),
                    info.get(JAVA_LONG, NativeAbi.FormationLayoutInfo.EVALUATIONS),
                    info.get(JAVA_INT, NativeAbi.FormationLayoutInfo.NARROWED) != 0,
                    targets);
        }
    }

    public static MemorySegment writeSettings(Arena arena, FormationConfig config) {
        var settings = NativeStructures.structure(arena, NativeAbi.FormationSettings.SIZE);
        settings.set(JAVA_LONG, NativeAbi.FormationSettings.MAXIMUM_ASSIGNMENTS, config.maximumAssignments());
        settings.set(JAVA_LONG, NativeAbi.FormationSettings.MAXIMUM_AGENTS, config.maximumAgents());
        settings.set(JAVA_LONG, NativeAbi.FormationSettings.MAXIMUM_SLOTS, config.maximumSlots());
        settings.set(JAVA_LONG, NativeAbi.FormationSettings.MAXIMUM_EVALUATIONS, config.maximumEvaluations());
        settings.set(JAVA_INT, NativeAbi.FormationSettings.SHAPE, config.shape().nativeValue());
        settings.set(JAVA_LONG, NativeAbi.FormationSettings.COLUMNS, config.columns());
        settings.set(JAVA_FLOAT, NativeAbi.FormationSettings.SPACING, config.spacing());
        settings.set(JAVA_FLOAT, NativeAbi.FormationSettings.CORRIDOR_WIDTH, config.corridorWidth());
        settings.set(JAVA_FLOAT, NativeAbi.FormationSettings.CLEARANCE_MARGIN, config.clearanceMargin());
        settings.set(JAVA_DOUBLE, NativeAbi.FormationSettings.SWITCH_PENALTY, config.switchPenalty());
        return settings;
    }

    public static MemorySegment writeSlots(Arena arena, List<FormationSlot> slots) {
        var data = arena.allocate(Math.multiplyExact((long) slots.size(), NativeAbi.FormationSlot.SIZE), 8);
        for (int i = 0; i < slots.size(); ++i) {
            long offset = (long) i * NativeAbi.FormationSlot.SIZE;
            var slot = slots.get(i);
            data.set(JAVA_LONG, offset + NativeAbi.FormationSlot.ID, slot.id());
            NativeGeometry.writeVec3(data, offset + NativeAbi.FormationSlot.POSITION, slot.position());
            data.set(JAVA_FLOAT, offset + NativeAbi.FormationSlot.CLEARANCE, slot.clearance());
        }
        return data;
    }

    public static FormationInfo readInfo(MemorySegment data) {
        return new FormationInfo(
                PathResultStatus.values()[data.get(JAVA_INT, NativeAbi.FormationInfo.STATUS)],
                FormationShape.fromNative(data.get(JAVA_INT, NativeAbi.FormationInfo.SHAPE)),
                data.get(JAVA_INT, NativeAbi.FormationInfo.NARROWED) != 0,
                data.get(JAVA_LONG, NativeAbi.FormationInfo.COLUMNS),
                data.get(JAVA_LONG, NativeAbi.FormationInfo.EVALUATIONS),
                data.get(JAVA_LONG, NativeAbi.FormationInfo.ASSIGNMENT_COUNT),
                data.get(JAVA_DOUBLE, NativeAbi.FormationInfo.TOTAL_COST));
    }

    public static List<FormationAssignment> readAssignments(MemorySegment data, long count) {
        var assignments = new ArrayList<FormationAssignment>(Math.toIntExact(count));
        for (long i = 0; i < count; ++i) {
            long offset = i * NativeAbi.FormationAssignment.SIZE;
            assignments.add(new FormationAssignment(
                    data.get(JAVA_LONG, offset + NativeAbi.FormationAssignment.AGENT),
                    data.get(JAVA_LONG, offset + NativeAbi.FormationAssignment.SLOT),
                    NativeGeometry.readVec3(data, offset + NativeAbi.FormationAssignment.POSITION),
                    data.get(JAVA_DOUBLE, offset + NativeAbi.FormationAssignment.COST)));
        }
        return assignments;
    }
}

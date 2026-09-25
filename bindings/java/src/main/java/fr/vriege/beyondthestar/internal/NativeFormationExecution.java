package fr.vriege.beyondthestar.internal;

import fr.vriege.beyondthestar.geometry.NavigationTransform;
import fr.vriege.beyondthestar.navigation.coordination.FormationConfig;
import fr.vriege.beyondthestar.navigation.coordination.FormationExecution;
import fr.vriege.beyondthestar.navigation.coordination.FormationResult;
import fr.vriege.beyondthestar.navigation.coordination.FormationSlot;
import fr.vriege.beyondthestar.navigation.coordination.ReservationRecoveryConfig;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;

/** Single-call formation publication with output storage admitted before mutation. */
public final class NativeFormationExecution {
    private NativeFormationExecution() {}

    public static FormationExecution navigate(
            NativeFunctions functions,
            MemorySegment engine,
            MemorySegment table,
            NativeReservationRecovery.Observations observations,
            int count,
            NavigationTransform frame,
            FormationConfig formation,
            List<FormationSlot> slots,
            ReservationRecoveryConfig recovery) {
        try (var arena = Arena.ofConfined()) {
            var buffers = NativeReservationRecovery.allocate(arena, count, recovery);
            var info = NativeMemory.structure(arena, NativeAbi.FormationInfo.SIZE);
            var assignments = arena.allocate(Math.multiplyExact((long) count, NativeAbi.FormationAssignment.SIZE), 8);
            functions.engineNavigateFormation(
                    observations.models(),
                    engine,
                    table,
                    observations.storage(),
                    count,
                    NativeGeometry.writeTransform(arena, frame),
                    NativeFormation.writeSettings(arena, formation),
                    NativeFormation.writeSlots(arena, slots),
                    slots.size(),
                    buffers.settings(),
                    info,
                    assignments,
                    count,
                    buffers.schedules(),
                    count,
                    buffers.points(),
                    recovery.maximumPoints(),
                    buffers.info());
            var placement = NativeFormation.readInfo(info);
            if (placement.assignmentCount() < 0 || placement.assignmentCount() > count)
                throw new IllegalStateException("invalid native formation assignment count");
            return new FormationExecution(
                    new FormationResult(
                            placement, NativeFormation.readAssignments(assignments, placement.assignmentCount())),
                    NativeReservationRecovery.read(buffers, count));
        }
    }
}

package fr.vriege.rgn.internal.coordination.formation;

import fr.vriege.rgn.geometry.NavigationTransform;
import fr.vriege.rgn.internal.calls.NativeFunctions;
import fr.vriege.rgn.internal.coordination.cbs.NativeCbsQuery;
import fr.vriege.rgn.internal.coordination.playback.NativePlaybackSchedule;
import fr.vriege.rgn.internal.coordination.reservation.NativeReservationRecovery;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.framework.memory.NativeStructures;
import fr.vriege.rgn.internal.geometry.NativeGeometry;
import fr.vriege.rgn.navigation.coordination.FormationConfig;
import fr.vriege.rgn.navigation.coordination.FormationExecution;
import fr.vriege.rgn.navigation.coordination.FormationResult;
import fr.vriege.rgn.navigation.coordination.FormationSlot;
import fr.vriege.rgn.navigation.coordination.ReservationRecoveryConfig;
import fr.vriege.rgn.navigation.engine.actions.ActionPredictor;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Objects;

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
            ReservationRecoveryConfig recovery,
            List<ActionPredictor> predictors) {
        return NativePlaybackSchedule.withPredictors(functions, predictors, (arena, callbacks, contexts) -> {
            var buffers = NativeReservationRecovery.allocate(arena, count, recovery);
            var info = NativeStructures.structure(arena, NativeAbi.FormationInfo.SIZE);
            var assignments = arena.allocate(Math.multiplyExact((long) count, NativeAbi.FormationAssignment.SIZE), 8);
            return NativeCbsQuery.borrow(
                    functions,
                    recovery.cbsSettings(),
                    () -> {
                        if (predictors.stream().allMatch(Objects::isNull))
                            functions
                                    .engineCoordination()
                                    .engineNavigateFormation(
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
                        else
                            functions
                                    .enginePlayback()
                                    .engineFormationPlayback(
                                            engine,
                                            table,
                                            observations.storage(),
                                            count,
                                            callbacks,
                                            contexts,
                                            NativeGeometry.writeTransform(arena, frame),
                                            NativeFormation.writeSettings(arena, formation),
                                            NativeFormation.writeSlots(arena, slots),
                                            slots.size(),
                                            buffers.settings(),
                                            info,
                                            assignments,
                                            count,
                                            NativeReservationRecovery.descriptor(arena, buffers, count));
                        var placement = NativeFormation.readInfo(info);
                        if (placement.assignmentCount() < 0 || placement.assignmentCount() > count)
                            throw new IllegalStateException("invalid native formation assignment count");
                        return new FormationExecution(
                                new FormationResult(
                                        placement,
                                        NativeFormation.readAssignments(assignments, placement.assignmentCount())),
                                NativeReservationRecovery.read(buffers, count));
                    },
                    buffers.cbsSettings());
        });
    }
}

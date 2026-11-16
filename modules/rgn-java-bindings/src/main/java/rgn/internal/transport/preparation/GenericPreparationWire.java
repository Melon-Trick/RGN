// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.preparation;

import java.lang.foreign.MemorySegment;
import java.util.Optional;
import rgn.internal.ffm.RgnMovementSequenceReport;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.movement.preparation.MovementPreparation.Report;
import rgn.movement.preparation.MovementPreparation.Sequence;
import rgn.movement.preparation.MovementPreparation.Statistics;
import rgn.support.Status;

/** Reads preparation facts of the remaining C/FFM plan owner. */
public final class GenericPreparationWire {
    private GenericPreparationWire() {}
    private static boolean flag(int value) {
        if (value != 0 && value != 1)
            throw new LinkageError("Invalid preparation presence");
        return value != 0;
    }
    public static Report report(Status status, MemorySegment value, long wireBytes) {
        boolean hasSequence = flag(RgnMovementSequenceReport.hasSequence(value));
        boolean hasQueries = flag(RgnMovementSequenceReport.hasQueries(value));
        if (hasQueries && !hasSequence || hasSequence != (status == Status.READY))
            throw new LinkageError("Invalid preparation result presence");
        var statistics = new Statistics(RgnMovementSequenceReport.totalWork(value),
                                        RgnMovementSequenceReport.work(value),
                                        RgnMovementSequenceReport.preparedPhases(value),
                                        RgnMovementSequenceReport.peakScratchBytes(value),
                                        RgnMovementSequenceReport.residentBytes(value),
                                        RgnMovementSequenceReport.peakRetainedBytes(value),
                                        RgnMovementSequenceReport.controlBytes(value),
                                        RgnMovementSequenceReport.conversionPeakBytes(value),
                                        RgnMovementSequenceReport.planBytes(value));
        var sequence = hasSequence
                           ? Optional.of(new Sequence(
                                 GeometryWire.revision(RgnMovementSequenceReport.source(value)),
                                 hasQueries ? Optional.of(GeometryWire.revision(
                                                  RgnMovementSequenceReport.queries(value)))
                                            : Optional.empty(),
                                 RgnMovementSequenceReport.duration(value),
                                 RgnMovementSequenceReport.cost(value)))
                           : Optional.<Sequence>empty();
        return new Report(status, GeometryWire.revision(RgnMovementSequenceReport.request(value)),
                          MovementWire.movementStatus(RgnMovementSequenceReport.detail(value)),
                          MovementWire.movementRefusal(RgnMovementSequenceReport.refusal(value)),
                          statistics, sequence, wireBytes);
    }
}

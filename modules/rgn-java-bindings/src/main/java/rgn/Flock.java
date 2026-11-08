// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Optional;
import rgn.GroundExecution.Observation;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.Vec3;
import rgn.internal.ffm.RgnFlockInfluence;
import rgn.internal.ffm.RgnFlockInput;
import rgn.internal.ffm.RgnFlockReport;
import rgn.internal.ffm.RgnNative;

import static java.lang.foreign.ValueLayout.JAVA_LONG;

/** Local steering preferences for a host-defined group in an observed population. */
public final class Flock {
    public record Influence(double radius, double weight) {}

    public record Settings(Influence separation, Influence cohesion, Influence alignment,
                           double separationSpeed, double cohesionSpeed) {}

    /** Group IDs are unsigned 64-bit patterns in snapshot actor order. Zero means unassigned. */
    public record Membership(Revision population, long[] groups) {}

    public record Request(int actorIndex, Observation observed, Revision frame,
                          Membership membership, Settings settings) {}

    public record Limits(long work, long maximumGroupBytes, long maximumScratchBytes,
                         long maximumCandidates, long maximumWireBytes) {
        public Limits {
            if (work < 0 || maximumGroupBytes < 0 || maximumScratchBytes < 0
                || maximumCandidates < 0 || maximumWireBytes < 0) {
                throw new IllegalArgumentException("Flock limits must be nonnegative");
            }
        }
    }

    public record Preferences(Optional<Vec3> separation, Optional<Vec3> cohesion,
                              Optional<Vec3> alignment, Optional<Vec3> velocity) {}

    public record Outcome(Status status, Optional<Preferences> preferences,
                          long candidates, long work, long wireBytes, long scratchPeakBytes) {}

    private Flock() {}

    /** Borrow a snapshot on its owner thread and an unchanged group table for this invocation. */
    public static Outcome evaluate(AvoidanceSnapshot snapshot, Request request, Limits limits) {
        var handle = snapshot.handle();
        var groups = request.membership().groups();
        int count = groups.length;
        long groupBytes = (long) count * JAVA_LONG.byteSize();
        if (request.actorIndex() < 0 || request.actorIndex() >= count) {
            return refused(Status.INVALID, 0);
        }
        if (groupBytes > limits.maximumGroupBytes()) {
            return refused(Status.MEMORY_LIMIT, 0);
        }
        if (count > limits.work()) {
            return refused(Status.WORK_LIMIT, 0);
        }
        try (var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, limits.maximumWireBytes(), 0);
            try {
                var input = input(wire, request, limits, limits.work() - count);
                var report = RgnFlockReport.allocate(wire);
                // A group IDs require O(A) encoding work and wire bytes. Charge
                // before the copy. The remaining credits cover native scratch
                // and evaluation; the shared snapshot is outside both caps.
                var membership = wire.allocate(groupBytes, JAVA_LONG.byteAlignment());
                MemorySegment.copy(groups, 0, membership, JAVA_LONG, 0, count);
                var status = Status.fromWire(RgnNative.rgnSteeringEvaluateFlock(handle, input, membership, count, report));
                return new Outcome(status, status == Status.READY ? Optional.of(preferences(report)) : Optional.empty(),
                    RgnFlockReport.candidates(report), count + RgnFlockReport.work(report), wire.used(),
                    RgnFlockReport.scratchPeakBytes(report));
            } catch (SteeringWire.Failure failure) {
                return refused(failure.status, wire.used());
            }
        }
    }

    private static Outcome refused(Status status, long wireBytes) {
        return new Outcome(status, Optional.empty(), 0, 0, wireBytes, 0);
    }

    private static MemorySegment input(SteeringWire wire, Request request, Limits limits, long nativeWork) {
        var input = RgnFlockInput.allocate(wire);
        var settings = request.settings();
        ExecutionWire.write(RgnFlockInput.observed(input), request.observed());
        GroundWire.write(RgnFlockInput.frame(input), request.frame());
        GroundWire.write(RgnFlockInput.population(input), request.membership().population());
        writeInfluence(RgnFlockInput.separation(input), settings.separation());
        writeInfluence(RgnFlockInput.cohesion(input), settings.cohesion());
        writeInfluence(RgnFlockInput.alignment(input), settings.alignment());
        RgnFlockInput.separationSpeed(input, settings.separationSpeed());
        RgnFlockInput.cohesionSpeed(input, settings.cohesionSpeed());
        RgnFlockInput.actorIndex(input, request.actorIndex());
        RgnFlockInput.work(input, nativeWork);
        RgnFlockInput.maximumGroupBytes(input, limits.maximumGroupBytes());
        RgnFlockInput.maximumScratchBytes(input, limits.maximumScratchBytes());
        RgnFlockInput.maximumCandidates(input, limits.maximumCandidates());
        return input;
    }

    private static void writeInfluence(MemorySegment output, Influence influence) {
        RgnFlockInfluence.radius(output, influence.radius());
        RgnFlockInfluence.weight(output, influence.weight());
    }

    private static Preferences preferences(MemorySegment report) {
        return new Preferences(
            vector(RgnFlockReport.separation(report), RgnFlockReport.hasSeparation(report)),
            vector(RgnFlockReport.cohesion(report), RgnFlockReport.hasCohesion(report)),
            vector(RgnFlockReport.alignment(report), RgnFlockReport.hasAlignment(report)),
            vector(RgnFlockReport.velocity(report), RgnFlockReport.hasVelocity(report)));
    }

    private static Optional<Vec3> vector(MemorySegment value, int present) {
        return present == 0 ? Optional.empty() : Optional.of(GroundWire.point(value));
    }
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.steering.modes;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Optional;
import rgn.geometry.Vec3;
import rgn.internal.ffm.RgnFlockInfluence;
import rgn.internal.ffm.RgnFlockInput;
import rgn.internal.ffm.RgnFlockReport;
import rgn.internal.ffm.RgnNative;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.internal.jni.motion.steering.NativePopulationGuidance;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.avoidance.NativeAvoidanceSnapshot;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.movement.Observation;
import rgn.support.Revision;
import rgn.support.Status;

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

    public record
        ActorRequest(int actorIndex, Observation observed, Revision frame, Settings settings) {}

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

    public record Outcome(Status status, Optional<Preferences> preferences, long candidates,
        long work, long wireBytes, long scratchPeakBytes) {}

    public record BatchLimits(Limits shared, int maximumRequests) {
        public BatchLimits {
            if (maximumRequests < 0) {
                throw new IllegalArgumentException("Maximum flock requests must be nonnegative");
            }
        }
    }

    /** One attempted request. Work excludes the encoding shared by the batch. */
    public record Evaluation(Status status, Optional<Preferences> preferences, long candidates,
        long work, long scratchPeakBytes) {}

    /** READY means all requests were attempted. Each evaluation carries its own status. */
    public record BatchOutcome(Status status, List<Evaluation> evaluations, int unprocessed,
        long work, long wireBytes, long scratchPeakBytes) {}

    private Flock() {}

    /** Borrow a snapshot on its owner thread and an unchanged group table for this invocation. */
    public static Outcome evaluate(AvoidanceSnapshot snapshot, Request request, Limits limits) {
        if (snapshot instanceof NativePopulation population)
            return NativePopulationGuidance.flock(population, request, limits);
        var handle = NativeAvoidanceSnapshot.handle(snapshot);
        var membership = request.membership();
        int count = membership.groups().length;
        if (!validIndex(request.actorIndex(), count)) {
            return refused(Status.INVALID, 0);
        }
        var status = groupStatus(count, limits);
        if (status != Status.READY) {
            return refused(status, 0);
        }
        try (var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, limits.maximumWireBytes(), 0);
            try {
                var actor = new ActorRequest(
                    request.actorIndex(), request.observed(), request.frame(), request.settings());
                var result =
                    encode(handle, wire, membership, limits).evaluate(actor, limits.work() - count);
                return new Outcome(result.status(), result.preferences(), result.candidates(),
                    count + result.work(), wire.used(), result.scratchPeakBytes());
            } catch (SteeringWire.Failure failure) {
                return refused(failure.status, wire.used());
            }
        }
    }

    /**
     * Borrow one unchanged membership and request list for a synchronous batch on the snapshot's owner thread.
     * Stops after the first work-limit refusal. The remaining suffix is reported as unprocessed.
     */
    public static BatchOutcome evaluateBatch(AvoidanceSnapshot snapshot, Membership membership,
        List<ActorRequest> requests, BatchLimits limits) {
        if (snapshot instanceof NativePopulation population)
            return NativePopulationGuidance.flockBatch(population, membership, requests, limits);
        var handle = NativeAvoidanceSnapshot.handle(snapshot);
        int requestCount = requests.size();
        if (requestCount > limits.maximumRequests()) {
            return refusedBatch(Status.MEMORY_LIMIT, requestCount, 0);
        }
        if (requestCount == 0) {
            return refusedBatch(Status.READY, 0, 0);
        }
        var shared = limits.shared();
        int groupCount = membership.groups().length;
        var preflight = groupStatus(groupCount, shared);
        if (preflight != Status.READY) {
            return refusedBatch(preflight, requestCount, 0);
        }
        try (var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, shared.maximumWireBytes(), 0);
            try {
                var call = encode(handle, wire, membership, shared);
                return evaluateBatch(call, requests, requestCount, shared.work(), wire.used());
            } catch (SteeringWire.Failure failure) {
                return refusedBatch(failure.status, requestCount, wire.used());
            }
        }
    }

    private static BatchOutcome evaluateBatch(
        Call call, List<ActorRequest> requests, int count, long work, long wireBytes) {
        var entries = new ArrayList<Evaluation>();
        long remaining = work - call.count();
        long peakScratch = 0;
        var status = Status.READY;
        var iterator = requests.iterator();
        // A groups are encoded once in O(A) work and wire bytes. For G
        // requests the result list costs O(G) Java storage. Each downcall
        // charges its own scratch and evaluation from the shared balance.
        while (entries.size() < count && iterator.hasNext()) {
            if (remaining == 0) {
                status = Status.WORK_LIMIT;
                break;
            }
            var result = call.evaluate(iterator.next(), remaining);
            entries.add(result);
            remaining -= result.work();
            peakScratch = Math.max(peakScratch, result.scratchPeakBytes());
            if (result.status() == Status.WORK_LIMIT) {
                status = Status.WORK_LIMIT;
                break;
            }
        }
        if (status == Status.READY && (entries.size() != count || iterator.hasNext())) {
            status = Status.INVALID;
        }
        return new BatchOutcome(status, Collections.unmodifiableList(entries),
            count - entries.size(), work - remaining, wireBytes, peakScratch);
    }

    private static BatchOutcome refusedBatch(Status status, int unprocessed, long wireBytes) {
        return new BatchOutcome(status, List.of(), unprocessed, 0, wireBytes, 0);
    }

    private static boolean validIndex(int index, int count) {
        return index >= 0 && index < count;
    }

    private static Status groupStatus(int count, Limits limits) {
        if ((long) count * JAVA_LONG.byteSize() > limits.maximumGroupBytes()) {
            return Status.MEMORY_LIMIT;
        }
        return count > limits.work() ? Status.WORK_LIMIT : Status.READY;
    }

    private static Outcome refused(Status status, long wireBytes) {
        return new Outcome(status, Optional.empty(), 0, 0, wireBytes, 0);
    }

    private static Call encode(
        MemorySegment snapshot, SteeringWire wire, Membership membership, Limits limits) {
        var input = RgnFlockInput.allocate(wire);
        var report = RgnFlockReport.allocate(wire);
        var groups = membership.groups();
        var encoded =
            wire.allocate((long) groups.length * JAVA_LONG.byteSize(), JAVA_LONG.byteAlignment());
        MemorySegment.copy(groups, 0, encoded, JAVA_LONG, 0, groups.length);
        GeometryWire.write(RgnFlockInput.population(input), membership.population());
        RgnFlockInput.maximumGroupBytes(input, limits.maximumGroupBytes());
        RgnFlockInput.maximumScratchBytes(input, limits.maximumScratchBytes());
        RgnFlockInput.maximumCandidates(input, limits.maximumCandidates());
        return new Call(snapshot, input, report, encoded, groups.length);
    }

    private record Call(MemorySegment snapshot, MemorySegment input, MemorySegment report,
        MemorySegment groups, int count) {
        Evaluation evaluate(ActorRequest request, long nativeWork) {
            if (!validIndex(request.actorIndex(), count)) {
                return new Evaluation(Status.INVALID, Optional.empty(), 0, 0, 0);
            }
            var settings = request.settings();
            // The observation writer sets the presence flags on every call.
            MovementWire.write(RgnFlockInput.observed(input), request.observed());
            GeometryWire.write(RgnFlockInput.frame(input), request.frame());
            writeInfluence(RgnFlockInput.separation(input), settings.separation());
            writeInfluence(RgnFlockInput.cohesion(input), settings.cohesion());
            writeInfluence(RgnFlockInput.alignment(input), settings.alignment());
            RgnFlockInput.separationSpeed(input, settings.separationSpeed());
            RgnFlockInput.cohesionSpeed(input, settings.cohesionSpeed());
            RgnFlockInput.actorIndex(input, request.actorIndex());
            RgnFlockInput.work(input, nativeWork);
            var status = NativeStatus.decode(
                RgnNative.rgnSteeringEvaluateFlock(snapshot, input, groups, count, report));
            return new Evaluation(status,
                status == Status.READY ? Optional.of(preferences(report)) : Optional.empty(),
                RgnFlockReport.candidates(report), RgnFlockReport.work(report),
                RgnFlockReport.scratchPeakBytes(report));
        }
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
        return present == 0 ? Optional.empty() : Optional.of(GeometryWire.point(value));
    }
}

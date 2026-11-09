// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.avoidance;

import java.lang.foreign.Arena;
import java.util.List;
import java.util.Objects;
import rgn.GroupStart.Actor;
import rgn.GroupStart.Limits;
import rgn.GroupStart.ProofEpoch;
import rgn.GroupStart.ProofLimits;
import rgn.GroupStart.Report;
import rgn.GroupStart.Separation;
import rgn.GroupStart.Snapshot;
import rgn.GroupStop.BoundsQuery;
import rgn.internal.ffm.RgnAvoidanceTrace;
import rgn.internal.ffm.RgnGroupStartReport;
import rgn.internal.ffm.RgnGroupStopBounds;
import rgn.internal.ffm.RgnNative;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.avoidance.NativeAvoidanceSnapshot;
import rgn.internal.transport.coordination.GroupWire;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.support.Revision;
import rgn.support.Status;

/** Verifies a host trajectory against a bounded snapshot of independent actors. */
public final class AvoidanceTrace {
    private AvoidanceTrace() {}

    /** The bounds query encloses the reference point over closed intervals relative to the observation. */
    public record Trace(Observation observation, Revision frame, State terminal, int actorIndex,
        double duration, double trackingError, BoundsQuery bounds) {
        public Trace {
            Objects.requireNonNull(bounds);
        }
    }

    /**
     * The caller supplies complete coverage and bounds all peers' displacement and hulls throughout
     * the horizon, including peers outside coverage. New actors cannot appear in the queried area.
     * Before publishing, the host validates world physics and compares the exact snapshot, clock
     * and observation. It applies the proved trace and submits receipts through the existing owner.
     * The snapshot, actors and bounds query are borrowed for this synchronous call.
     */
    public static Report verify(
        Snapshot snapshot, List<Actor> actors, Trace trace, Separation separation, Limits limits) {
        int actorCount = actors.size();
        var preflight = GroupWire.preflight(actorCount, 1, 1, RgnAvoidanceTrace.sizeof(), limits);
        if (preflight != Status.READY) {
            return new Report(preflight, 0, 0);
        }
        return verifyTrace(trace,
            (call, candidate, result)
                -> RgnNative.rgnVerifyAvoidanceTrace(
                    GroupWire.input(call, snapshot, separation, limits),
                    GroupWire.actors(call, actors, actorCount), actorCount, candidate, result));
    }

    /** Borrows one observed population on its owner thread, under the same host publication contract. */
    public static Report verify(
        AvoidanceSnapshot snapshot, ProofEpoch epoch, Trace trace, ProofLimits limits) {
        var handle = NativeAvoidanceSnapshot.handle(snapshot);
        var preflight = GroupWire.preflightProof(1, 1, RgnAvoidanceTrace.sizeof(), limits);
        if (preflight != Status.READY) {
            return new Report(preflight, 0, 0);
        }
        return verifyTrace(trace,
            (call, candidate, result)
                -> RgnNative.rgnVerifyAvoidanceTraceWithSnapshot(
                    GroupWire.proofInput(call, epoch, limits), handle, candidate, result));
    }

    private static Report verifyTrace(Trace trace, GroupWire.ProofCall invoke) {
        // The single trace uses O(1) wire storage and one upcall stub.
        // An existing population is borrowed in O(1). The raw call also
        // charges O(A) conversion bytes for its A observations.
        try (var call = Arena.ofConfined()) {
            var candidate = RgnAvoidanceTrace.allocate(call);
            MovementWire.write(RgnAvoidanceTrace.observation(candidate), trace.observation());
            GeometryWire.write(RgnAvoidanceTrace.frame(candidate), trace.frame());
            GeometryWire.write(RgnAvoidanceTrace.terminal(candidate), trace.terminal());
            RgnAvoidanceTrace.actorIndex(candidate, trace.actorIndex());
            RgnAvoidanceTrace.duration(candidate, trace.duration());
            RgnAvoidanceTrace.trackingError(candidate, trace.trackingError());
            var callback = new GroupWire.BoundsCallback(user -> trace.bounds());
            RgnAvoidanceTrace.bounds(
                candidate, RgnGroupStopBounds.allocate(callback::bounds, call));
            var result = RgnGroupStartReport.allocate(call);
            var status = NativeStatus.decode(invoke.verify(call, candidate, result));
            callback.rethrow("RGN avoidance trace bounds callback failed");
            return GroupWire.report(status, result);
        }
    }
}

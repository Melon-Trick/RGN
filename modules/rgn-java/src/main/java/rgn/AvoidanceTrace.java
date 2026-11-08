// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.util.List;
import java.util.Objects;
import rgn.GroundExecution.Observation;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroupStart.Actor;
import rgn.GroupStart.Limits;
import rgn.GroupStart.Report;
import rgn.GroupStart.Separation;
import rgn.GroupStart.Snapshot;
import rgn.GroupStop.BoundsQuery;
import rgn.internal.ffm.RgnAvoidanceTrace;
import rgn.internal.ffm.RgnGroupStartReport;
import rgn.internal.ffm.RgnGroupStopBounds;
import rgn.internal.ffm.RgnNative;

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
    public static Report verify(Snapshot snapshot, List<Actor> actors, Trace trace,
                                Separation separation, Limits limits) {
        int actorCount = actors.size();
        var preflight = GroupWire.preflight(actorCount, 1, 1, RgnAvoidanceTrace.sizeof(), limits);
        if (preflight != Status.READY) {
            return new Report(preflight, 0, 0);
        }
        // The single trace uses O(1) wire storage and one upcall stub.
        // Population conversion and proof use the existing actor and native quotas.
        try (var call = Arena.ofConfined()) {
            var nativeActors = GroupWire.actors(call, actors, actorCount);
            var input = GroupWire.input(call, snapshot, separation, limits);
            var candidate = RgnAvoidanceTrace.allocate(call);
            ExecutionWire.write(RgnAvoidanceTrace.observation(candidate), trace.observation());
            GroundWire.write(RgnAvoidanceTrace.frame(candidate), trace.frame());
            GroundWire.write(RgnAvoidanceTrace.terminal(candidate), trace.terminal());
            RgnAvoidanceTrace.actorIndex(candidate, trace.actorIndex());
            RgnAvoidanceTrace.duration(candidate, trace.duration());
            RgnAvoidanceTrace.trackingError(candidate, trace.trackingError());
            var callback = new GroupWire.BoundsCallback(user -> trace.bounds());
            RgnAvoidanceTrace.bounds(candidate, RgnGroupStopBounds.allocate(callback::bounds, call));
            var result = RgnGroupStartReport.allocate(call);
            var status = Status.fromWire(RgnNative.rgnVerifyAvoidanceTrace(input, nativeActors, actorCount,
                candidate, result));
            callback.rethrow("RGN avoidance trace bounds callback failed");
            return GroupWire.report(status, result);
        }
    }
}

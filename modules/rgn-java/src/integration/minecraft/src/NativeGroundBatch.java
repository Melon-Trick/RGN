// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.io.IOException;
import java.nio.file.Path;
import java.util.Optional;
import rgn.GroundExecution;
import rgn.GroundExecution.Command;
import rgn.GroundExecution.CommandKind;
import rgn.GroundExecution.Disposition;
import rgn.GroundExecution.Event;
import rgn.GroundExecution.Issue;
import rgn.GroundExecution.Observation;
import rgn.GroundExecution.Receipt;
import rgn.GroundHost;
import rgn.GroundPlanner;
import rgn.GroundPlanner.Plan;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundSequenceRequest;
import rgn.minecraft.transport.PlayerWire.Revoke;

/** Owns the native admission and receipts for one connected sampled Ground batch. */
final class NativeGroundBatch {
    private final Revision owner;
    private final Plan plan;
    private final GroundExecution execution;
    private Observation observed;
    private Command pending;

    static long traceBytes() {
        return Long.getLong("rgn.minecraft.player.ground-trace-bytes", 0);
    }

    static GroundSequenceRequest.Limits limits() {
        long bytes = Long.getLong("rgn.minecraft.player.phase-bytes", 0);
        return new GroundSequenceRequest.Limits(Long.getLong("rgn.minecraft.player.phase-work", 0),
            Long.getLong("rgn.minecraft.player.ground-input-bytes", 0), 1, 1, bytes, bytes, bytes, bytes);
    }

    NativeGroundBatch(Revision owner, GroundSequenceRequest request, GroundHost host) {
        this.owner = owner;
        try {
            plan = GroundPlanner.load(Path.of(System.getProperty("rgn.minecraft.native"))).prepare(request, host);
        } catch (IOException error) {
            throw new IllegalStateException("Cannot load native Ground planning", error);
        }
        try {
            var phase = plan.phase(0).orElseThrow();
            require(phase.initial().equals(request.start()) && phase.terminal().equals(request.goal())
                && phase.duration() == request.phases().getFirst().duration()
                && phase.contact() == request.sampledMoves().getFirst().contact(),
                "Prepared Ground batch lost its endpoints or contact");
            execution = plan.admit(owner);
        } catch (RuntimeException | Error error) {
            plan.close();
            throw error;
        }
        observed = new Observation(request.body(), request.world(), 1, 0, request.start(), Optional.empty());
    }

    long begin() {
        propose(CommandKind.BEGIN);
        return pending.sequence();
    }

    long advance(State state) {
        acknowledge(state, 0, Optional.of(owner), Event.BEGAN);
        propose(CommandKind.ADVANCE);
        require(pending.finalAdvance() && pending.begin() == 0, "Expected one complete native Ground batch");
        return pending.sequence();
    }

    Revoke release() { return new Revoke(owner, pending.sequence()); }

    long complete(State state, int appliedTicks) {
        require(pending != null && pending.end() == appliedTicks, "Incomplete native Ground batch receipt");
        acknowledge(state, appliedTicks, Optional.empty(), Event.COMPLETED);
        require(execution.report().arrival().orElseThrow().equals(observed),
            "Native arrival must match the observed body");
        long work = execution.report().work();
        plan.close();
        return work;
    }

    void unresolved() {
        if (pending != null) {
            execution.acknowledge(new Receipt(owner, pending.sequence(), Disposition.UNKNOWN,
                Issue.NONE, Status.READY, Optional.empty()));
        }
    }

    private void propose(CommandKind kind) {
        pending = execution.propose(observed, plan.report().duration()).command().orElseThrow();
        require(pending.kind() == kind, "Unexpected native Ground batch command");
    }

    private void acknowledge(State state, double time, Optional<Revision> holder, Event expected) {
        observed = new Observation(observed.body(), observed.source(), observed.version() + 1, time, state, holder);
        var receipt = new Receipt(owner, pending.sequence(), Disposition.APPLIED, Issue.NONE, Status.READY,
            Optional.of(observed));
        var report = execution.acknowledge(receipt);
        pending = null;
        require(report.event() == expected, "Native Ground batch receipt was refused: " + report);
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new IllegalStateException(message);
        }
    }
}

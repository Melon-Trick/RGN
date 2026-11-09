// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.io.IOException;
import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import rgn.minecraft.transport.PlayerWire.Revoke;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.movement.preparation.MovementPreparation;
import rgn.movement.preparation.MovementSequenceRequest;
import rgn.movement.preparation.PreparationLimits;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Event;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.ground.GroundHost;
import rgn.support.Revision;
import rgn.support.Status;

/** Owns native admission and receipts for a connected sampled sequence. */
final class NativeGroundBatch {
    private final Revision owner;
    private final NavigationPlan plan;
    private final MovementExecution execution;
    private final List<MovementSequenceRequest.Phase> phases;
    private Observation observed;
    private Command pending;
    private int phaseIndex;

    static long traceBytes() {
        return Long.getLong("rgn.minecraft.player.ground-trace-bytes", 0);
    }

    static PreparationLimits limits() {
        return limits(1);
    }

    static PreparationLimits limits(int phases) {
        long bytes = Long.getLong("rgn.minecraft.player.phase-bytes", 0);
        return new PreparationLimits(Long.getLong("rgn.minecraft.player.phase-work", 0),
            Long.getLong("rgn.minecraft.player.ground-input-bytes", 0), phases, phases, bytes, bytes, bytes, bytes);
    }

    NativeGroundBatch(Revision owner, MovementSequenceRequest request, GroundHost host) {
        this(load(), owner, request, host);
    }

    private static MovementPreparation load() {
        try {
            return MovementPreparation.load(Path.of(System.getProperty("rgn.minecraft.native")));
        } catch (IOException error) {
            throw new IllegalStateException("Cannot load native Ground planning", error);
        }
    }

    NativeGroundBatch(MovementPreparation planner, Revision owner, MovementSequenceRequest request, GroundHost host) {
        this.owner = owner;
        phases = List.copyOf(request.phases());
        plan = planner.prepare(request, host);
        try {
            require(plan.report().phases() == phases.size(), "Prepared Ground sequence changed its phase count");
            for (int index = 0; index < phases.size(); ++index) {
                var phase = plan.phase(index).orElseThrow();
                var declared = phases.get(index);
                var move = request.sampledMoves().get(declared.moveIndex());
                require(phase.initial().equals(move.initial()) && phase.terminal().equals(declared.endpoint())
                    && phase.duration() == declared.duration() && phase.contact() == move.contact()
                    && phase.model().equals(move.model()), "Prepared Ground sequence changed its declaration");
            }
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

    void cancelUnstarted() {
        require(pending == null && observed.version() == 1 && execution.report().authority() == Authority.FREE,
            "The sampled sequence cannot be closed as unstarted");
        plan.close();
    }

    long advance(State state) {
        acknowledge(state, observed.time(), Optional.of(owner), Event.BEGAN);
        propose(CommandKind.ADVANCE);
        require(pending.phaseFinal() && pending.begin() == 0 && pending.end() == duration()
            && pending.finalAdvance() == (phaseIndex + 1 == phases.size()), "Unexpected native Ground advance window");
        return pending.sequence();
    }

    long transition(State state, int appliedTicks) {
        require(pending != null && !pending.finalAdvance() && pending.end() == appliedTicks,
            "Incomplete native Ground junction receipt");
        acknowledge(state, observed.time() + appliedTicks, Optional.of(owner), Event.ADVANCED);
        ++phaseIndex;
        propose(CommandKind.TRANSITION);
        return pending.sequence();
    }

    Revoke release() { return new Revoke(owner, pending.sequence()); }

    long complete(State state, int appliedTicks) {
        require(pending != null && pending.finalAdvance() && pending.end() == appliedTicks,
            "Incomplete native Ground sequence receipt");
        acknowledge(state, observed.time() + appliedTicks, Optional.empty(), Event.COMPLETED);
        require(execution.report().arrival().orElseThrow().equals(observed),
            "Native arrival must match the observed body");
        long work = execution.report().work();
        plan.close();
        return work;
    }

    void unresolved() {
        if (pending != null) {
            unknownReceipt();
        } else if (execution.report().authority() == Authority.FREE) {
            plan.close();
        } else {
            execution.requestInterruption();
        }
    }

    void loseFinal(Revoke confirmation) {
        require(pending != null && pending.finalAdvance() && release().equals(confirmation),
            "Wrong final application missing from the sampled sequence");
        var report = unknownReceipt();
        require(report.authority() == Authority.UNKNOWN && report.issue() == Issue.OUTCOME_UNKNOWN
            && report.pendingSequence() == pending.sequence() && execution.propose(observed, duration()).command().isEmpty(),
            "Missing application did not retain sampled sequence authority");
    }

    long completeUnknown() {
        var report = execution.report();
        require(report.authority() == Authority.UNKNOWN && report.pendingSequence() == pending.sequence()
            && report.arrival().isEmpty(), "Physical rest cannot resolve a missing application");
        try {
            plan.close();
        } catch (PlanningException error) {
            if (error.report().status() == Status.AUTHORITY_UNRESOLVED) {
                return pending.sequence();
            }
            throw error;
        }
        throw new IllegalStateException("Sampled plan closed with unresolved authority");
    }

    private MovementExecution.Report unknownReceipt() {
        return execution.acknowledge(new Receipt(owner, pending.sequence(), Disposition.UNKNOWN,
            Issue.NONE, Status.READY, Optional.empty()));
    }

    private void propose(CommandKind kind) {
        pending = execution.propose(observed, duration()).command().orElseThrow();
        require(pending.kind() == kind, "Unexpected native Ground batch command");
    }

    private double duration() { return phases.get(phaseIndex).duration(); }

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

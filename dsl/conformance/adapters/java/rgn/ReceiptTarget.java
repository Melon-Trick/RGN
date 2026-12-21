// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import static rgn.JourneyPilot.require;

import java.util.Optional;
import rgn.JniMixedJourneyContract.Pilot;
import rgn.geometry.Vec3;
import rgn.mission.MissionStatus;
import rgn.mission.RobotJourney;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Event;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution.SampleResult;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Perturb the response only after the physical target has applied the first advance. */
final class ReceiptTarget implements RobotJourney.Target {
    enum Fault {
        NONE(0), LOST(11), DUPLICATE(12), LATE(13), TAKEOVER(14), CALLBACK(28);

        final int scenario;
        Fault(int scenario) { this.scenario = scenario; }
    }

    private final Pilot pilot;
    private final Fault fault;
    private Receipt previous;
    private Receipt advance;
    private CommandKind last;
    private boolean pending;
    private int reconciliations;
    private IllegalStateException failure;
    Runnable duringSubmit;

    ReceiptTarget(Pilot pilot, Fault fault, Receipt previous) {
        this.pilot = pilot;
        this.fault = fault;
        this.previous = previous;
    }

    @Override
    public Receipt submit(Command command, Optional<SampleResult> samples, QueryContext context) {
        require(!pending, "resubmission before reconciliation");
        if (duringSubmit != null && command.sequence() == 2) {
            duringSubmit.run();
            duringSubmit = null;
        }
        var receipt = pilot.submit(command, samples, context);
        last = command.kind();
        if (receipt.sequence() == 1 && fault == Fault.DUPLICATE)
            previous = receipt;
        if (receipt.sequence() != 2)
            return receipt;
        require(last == CommandKind.ADVANCE &&
                    !receipt.observation().orElseThrow().state().velocity().equals(new Vec3(0, 0, 0)),
                "fault must follow physical motion");
        advance = receipt;
        if (fault == Fault.NONE)
            return receipt;
        pending = true;
        if (fault == Fault.CALLBACK) {
            failure = new IllegalStateException("receipt channel closed");
            throw failure;
        }
        if (fault == Fault.DUPLICATE || fault == Fault.LATE)
            return previous;
        return new Receipt(receipt.execution(), receipt.sequence(), Disposition.UNKNOWN,
                           Issue.NONE, Status.READY, Optional.empty());
    }

    @Override
    public Receipt reconcile(Revision execution, long sequence, QueryContext context) {
        require(pending && execution.equals(advance.execution()) && sequence == advance.sequence()
                    && context.consume(1), "only reconcile the missing receipt");
        ++reconciliations;
        pending = false;
        return advance;
    }

    boolean pending() { return pending; }

    void verifyStep(RobotJourney.Step step) {
        require(step.cause().orElse(null) == (pending ? failure : null), "original callback cause");
        if (!pending)
            return;
        require(pilot.effects.size() == 2, "one physical advance");
        if (fault == Fault.DUPLICATE || fault == Fault.LATE) {
            require(step.event() == Event.IGNORED && step.status() == MissionStatus.INVALID_INPUT,
                    "mismatched receipt must be ignored");
            require(fault == Fault.LATE
                        ? !previous.execution().equals(advance.execution()) &&
                              previous.sequence() == advance.sequence()
                        : previous.execution().equals(advance.execution()) &&
                              previous.sequence() != advance.sequence(), "mismatch axis");
        } else {
            var expected = fault == Fault.CALLBACK ? MissionStatus.CALLBACK_FAILURE
                                                   : MissionStatus.READY;
            require(step.event() == Event.AWAITING_RECEIPT && step.status() == expected,
                    "ambiguous effect requires reconciliation");
        }
    }

    Receipt verifiedAdvance() {
        require(!pending && reconciliations == (fault == Fault.NONE ? 0 : 1),
                "exactly one reconciliation per fault");
        if (fault == Fault.TAKEOVER)
            require(last == CommandKind.INTERRUPT && pilot.effects.size() == 3 &&
                        pilot.observed().owner().isEmpty() &&
                        pilot.observed().state().velocity().equals(new Vec3(0, 0, 0)),
                    "takeover requires observed braking and release");
        return advance;
    }
}

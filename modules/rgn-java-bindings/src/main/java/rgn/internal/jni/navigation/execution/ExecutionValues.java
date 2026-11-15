// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.execution;

import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.movement.MovementValues;
import rgn.internal.jni.navigation.following.NativeFollowing;
import rgn.motion.following.PathFollowing;
import rgn.movement.MovementModel.Sample;
import rgn.movement.MovementRefusal;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.support.Status;

/** Copied public values over the existing native authority. No lifecycle/cache/state machine. */
public final class ExecutionValues {
    private ExecutionValues() {}
    public static PathFollowing.Admission following(NativeFollowing.Result result,
                                                    MovementExecution execution) {
        var admission = result.admission();
        var policy = result.following().map(
            v
            -> new PathFollowing.Policy(MovementValues.status(v.detail()), v.input(),
                                        v.permissions(), v.policy(), v.configuration(), v.work(),
                                        v.residentBytes(), v.peakBytes(), v.controlBytes()));
        return new PathFollowing.Admission(admission.status(), admission.committed(), policy,
                                           admission.execution().map(ExecutionValues::report),
                                           admission.committed() ? Optional.of(execution)
                                                                 : Optional.empty(),
                                           admission.failure(), admission.work());
    }
    private static void failure(Optional<Throwable> cause) {
        if (cause.isPresent())
            throw new ExecutionException(Status.CALLBACK_FAILURE, cause.orElseThrow());
    }
    public static MovementExecution.Report report(NativeExecution.Result value) {
        Objects.requireNonNull(value);
        failure(value.failure());
        var v = value.execution().orElseThrow(() -> new ExecutionException(Status.ABSENT, null));
        return report(v);
    }
    public static MovementExecution.Report report(NativeExecution.Snapshot v) {
        Objects.requireNonNull(v);
        return new MovementExecution.Report(
            v.event(), v.phase(), v.authority(), v.issue(), MovementValues.status(v.detail()),
            v.work(), v.movementIndex(), v.pendingSequence().orElse(0), v.elapsed(),
            v.movementElapsed(), v.interruptionRequested(), v.arrival(), v.recovery());
    }
    public static MovementExecution.Command command(NativeExecution.Command v) {
        Objects.requireNonNull(v);
        return new MovementExecution.Command(
            v.execution(), v.sequence(), v.kind(), v.before(), v.candidate().phase(), v.begin(),
            v.end(), v.phaseFinal(), v.releasesAtPhaseEnd(), v.regionalRevision(),
            v.regionalContinuation(), v.coordination(), v.steeringBoundary());
    }
    public static MovementExecution.Proposal proposal(NativeExecution.Result value) {
        return new MovementExecution.Proposal(report(value),
                                              value.command().map(ExecutionValues::command));
    }
    public static NativeExecution.Receipt receipt(MovementExecution.Receipt value) {
        Objects.requireNonNull(value);
        // A callback may report COLLISION, but the historical public receipt
        // protocol accepts only this exact movement subset. Reject non-equivalent
        // statuses instead of quietly certifying or inventing a movement reason.
        var status = Objects.requireNonNull(value.movement());
        switch (status) {
        case READY, REFUSED, UNSUPPORTED, INVALID, STALE, WORK_LIMIT, MEMORY_LIMIT,
            ALLOCATION_FAILURE, CALLBACK_FAILURE, NUMERIC_RANGE, MISSING_DATA -> {
        }
        default -> throw new ExecutionException(Status.INVALID, null);
        }
        return new NativeExecution.Receipt(value.execution(), value.sequence(), value.disposition(),
                                           value.issue(), MovementValues.callback(status),
                                           MovementRefusal.NONE, value.observation(),
                                           value.regionalRevision(), value.regionalContinuation(),
                                           value.coordination(), value.steeringBoundary());
    }
    public static MovementExecution.Reference reference(Sample value) {
        Objects.requireNonNull(value);
        return new MovementExecution.Reference(value.state().position(), value.state().velocity(),
                                               value.acceleration(), value.state().hostState());
    }
    public static MovementExecution.SampleResult samples(NativeExecution.Samples value) {
        Objects.requireNonNull(value);
        failure(value.failure());
        Optional<MovementExecution.References> references = Optional.empty();
        if (value.status() == Status.READY) {
            references = Optional.of(new MovementExecution.References(
                reference(value.begin().orElseThrow(
                    () -> new LinkageError("Missing initial native sample"))),
                reference(value.end().orElseThrow(
                    () -> new LinkageError("Missing terminal native sample")))));
        }
        return new MovementExecution.SampleResult(value.status(), value.work(), references);
    }
}

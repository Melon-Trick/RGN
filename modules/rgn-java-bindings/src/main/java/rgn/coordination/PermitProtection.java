// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.coordination;

import java.util.OptionalDouble;
import rgn.coordination.PhaseCoordination.Permit;
import rgn.internal.jni.coordination.NativePermitProtection;
import rgn.movement.Observation;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution;
import rgn.support.Revision;
import rgn.support.Status;

/** One host registration; close can refuse until its effects are observed as settled. */
public interface PermitProtection extends AutoCloseable {
    enum State { IDLE, OFFERED, COMMITTED, RETIRING }

    public record Report(Status status, State state, OptionalDouble protectedUntil, long work) {}

    /** The host provides an identity unique to this registration and a fixed native byte cap. */
    static PermitProtection open(long identity, long maximumBytes) {
        return NativePermitProtection.open(identity, maximumBytes);
    }

    public Report read();

    public Report offer(Permit permit, Observation before);

    public Report revoke(Revision permit);

    /** Commit the pending first effect in the host transaction, after all other fallible checks. */
    public Report commit(
        MovementExecution execution, Command command, Observation before, long maximumWork);

    /** Checks the current pending command and observation against committed or retiring protection.
     * READY denotes a match, REFUSED denotes a mismatch, and ABSENT or STALE denotes an invalidated
     * pending command reference. The check leaves the registration and execution intact. */
    public Report matches(MovementExecution execution, Command command, Observation observed);

    /** Complete from the observed endpoint of the pending final advance before acknowledgement. */
    public Report complete(MovementExecution execution, Command command, Observation endpoint,
        double positionTolerance, double velocityTolerance);

    /** The joint fallback must already have been validated and applied by the host. */
    public Report completeVerifiedStop(MovementExecution execution, Receipt result);

    @Override public void close();
}

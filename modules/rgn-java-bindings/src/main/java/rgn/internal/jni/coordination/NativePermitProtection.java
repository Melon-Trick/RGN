// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.coordination;
import java.util.Objects;
import rgn.coordination.PermitProtection;
import rgn.coordination.PhaseCoordination.Permit;
import rgn.internal.jni.navigation.execution.BoundExecution;
import rgn.internal.jni.navigation.execution.ExecutionValues;
import rgn.internal.jni.navigation.execution.NativeExecution;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.internal.jni.support.NativeOwner;
import rgn.movement.Observation;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.support.Revision;
import rgn.support.Status;

/** Sole fixed native registration. It borrows actual pending commands; it never applies effects. */
public final class NativePermitProtection extends NativeOwner.View implements PermitProtection {
    private final RegistrationOwner owner;
    private NativePermitProtection(long handle) { this(new RegistrationOwner(handle)); }
    private NativePermitProtection(RegistrationOwner owner) {
        super(owner);
        this.owner = owner;
    }
    private static final class RegistrationOwner extends NativeOwner {
        RegistrationOwner(long handle) { super(handle); }
        @Override
        protected void destroy(long handle) {
            available();
            var result = destroyValue(handle);
            if (result != Status.READY)
                throw new ExecutionException(result, null);
        }
    }
    private long openHandle() {
        try {
            return enter();
        } catch (WrongThreadException wrong) {
            throw new IllegalStateException("The permit protection belongs to another thread",
                                            wrong);
        }
    }
    private static void available() {
        if (NativeRawQuery.ownerCallActive())
            throw new ExecutionException(Status.REENTRANT, null);
    }
    public static PermitControls controls() {
        available();
        return controlsValue();
    }
    public static NativePermitProtection open(long identity, long maximumBytes) {
        if (identity == 0 || maximumBytes < 0)
            throw new IllegalArgumentException("Invalid permit registration");
        available();
        return createValue(identity, maximumBytes);
    }
    @Override
    public void close() {
        try {
            owner.close();
        } catch (WrongThreadException wrong) {
            throw new IllegalStateException("The permit protection belongs to another thread",
                                            wrong);
        }
    }
    @Override
    public Report read() {
        available();
        long handle = openHandle();
        try {
            return readValue(handle);
        } finally {
            leave();
        }
    }
    @Override
    public Report offer(Permit permit, Observation before) {
        Objects.requireNonNull(permit);
        Objects.requireNonNull(before);
        available();
        long handle = openHandle();
        try {
            return offerValue(handle, permit, before);
        } finally {
            leave();
        }
    }
    @Override
    public Report revoke(Revision permit) {
        Objects.requireNonNull(permit);
        available();
        long handle = openHandle();
        try {
            return revokeValue(handle, permit);
        } finally {
            leave();
        }
    }
    @Override
    public Report commit(MovementExecution execution, Command command, Observation before,
                         long maximumWork) {
        Objects.requireNonNull(command);
        Objects.requireNonNull(before);
        if (maximumWork < 0)
            throw new IllegalArgumentException("Negative registration work cap");
        available();
        var owner = BoundExecution.nativeOwner(execution);
        long handle = openHandle();
        try {
            return commitValue(handle, owner, command.execution(), command.sequence(), before,
                               maximumWork);
        } finally {
            leave();
        }
    }
    @Override
    public Report complete(MovementExecution execution, Command command, Observation endpoint,
                           double positionTolerance, double velocityTolerance) {
        Objects.requireNonNull(command);
        Objects.requireNonNull(endpoint);
        available();
        var owner = BoundExecution.nativeOwner(execution);
        long handle = openHandle();
        try {
            return completeValue(handle, owner, command.execution(), command.sequence(), endpoint,
                                 positionTolerance, velocityTolerance);
        } finally {
            leave();
        }
    }
    @Override
    public Report matches(MovementExecution execution, Command command, Observation observed) {
        Objects.requireNonNull(command);
        Objects.requireNonNull(observed);
        available();
        var authority = BoundExecution.nativeOwner(execution);
        long handle = openHandle();
        try {
            return matchesValue(handle, authority, command.execution(), command.sequence(),
                                observed);
        } finally {
            leave();
        }
    }
    @Override
    public Report completeVerifiedStop(MovementExecution execution, Receipt receipt) {
        var value = ExecutionValues.receipt(Objects.requireNonNull(receipt));
        available();
        var owner = BoundExecution.nativeOwner(execution);
        long handle = openHandle();
        try {
            return stopValue(handle, owner, value);
        } finally {
            leave();
        }
    }
    private static native PermitControls controlsValue();
    private static native NativePermitProtection createValue(long identity, long maximumBytes);
    private static native Report readValue(long handle);
    private static native Report offerValue(long handle, Permit permit, Observation before);
    private static native Report revokeValue(long handle, Revision revision);
    private static native Report commitValue(long handle, NativeExecution.Owner execution,
                                             Revision revision, long sequence, Observation before,
                                             long maximumWork);
    private static native Report matchesValue(long handle, NativeExecution.Owner execution,
                                              Revision revision, long sequence,
                                              Observation observed);
    private static native Report completeValue(long handle, NativeExecution.Owner execution,
                                               Revision revision, long sequence,
                                               Observation endpoint, double positionTolerance,
                                               double velocityTolerance);
    private static native Report stopValue(long handle, NativeExecution.Owner execution,
                                           NativeExecution.Receipt receipt);
    private static native Status destroyValue(long handle);
}

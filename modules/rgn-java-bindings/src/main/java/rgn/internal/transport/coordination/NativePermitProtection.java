// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.coordination;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.OptionalDouble;
import rgn.coordination.PermitProtection;
import rgn.coordination.PhaseCoordination.Permit;
import rgn.internal.ffm.RgnExecutionReceipt;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnObservation;
import rgn.internal.ffm.RgnPermitEffectKey;
import rgn.internal.ffm.RgnPermitProtectionReport;
import rgn.internal.ffm.RgnPhasePermitInput;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.runtime.navigation.NativeExecution;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.execution.ExecutionWire;
import rgn.movement.Observation;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution;
import rgn.support.Revision;
import rgn.support.Status;

import static java.lang.foreign.ValueLayout.ADDRESS;

/** Sole thread-confined registration; all physical effects remain under host control. */
public final class NativePermitProtection implements PermitProtection {
    private final Thread owner = Thread.currentThread();
    private final Arena lifetime;
    private final MemorySegment output;
    private final MemorySegment key;
    private final MemorySegment observation;
    private final MemorySegment receipt;
    private final MemorySegment revision;
    private final MemorySegment metadata;
    private MemorySegment handle;

    private NativePermitProtection(Arena lifetime) {
        this.lifetime = lifetime;
        output = RgnPermitProtectionReport.allocate(lifetime);
        key = RgnPermitEffectKey.allocate(lifetime);
        observation = RgnObservation.allocate(lifetime);
        receipt = RgnExecutionReceipt.allocate(lifetime);
        revision = RgnRevision.allocate(lifetime);
        metadata = RgnPhasePermitInput.allocate(lifetime);
    }

    /** The host supplies an identity unique to this registration's lifetime and a fixed native byte cap. */
    public static PermitProtection open(long identity, long maximumBytes) {
        if (identity == 0 || maximumBytes < 0) {
            throw new IllegalArgumentException("Invalid permit protection identity or byte cap");
        }
        var lifetime = Arena.ofConfined();
        try (var call = Arena.ofConfined()) {
            // A fixed set of wire buffers is allocated once and reused across effects.
            var registration = new NativePermitProtection(lifetime);
            var address = call.allocate(ADDRESS);
            var status = NativeStatus.decode(
                RgnNative.rgnPermitProtectionCreate(identity, maximumBytes, address));
            if (status != Status.READY) {
                throw new ExecutionException(status, null);
            }
            registration.handle = address.get(ADDRESS, 0);
            return registration;
        } catch (RuntimeException | Error failure) {
            lifetime.close();
            throw failure;
        }
    }

    public Report read() {
        requireOpen();
        return read(RgnNative.rgnPermitProtectionRead(handle, output));
    }

    public Report offer(Permit permit, Observation before) {
        requireOpen();
        ExecutionWire.writePermitMetadata(metadata, permit);
        ExecutionWire.write(observation, before);
        return read(RgnNative.rgnPermitProtectionOffer(handle, metadata, observation, output));
    }

    public Report revoke(Revision permit) {
        requireOpen();
        GeometryWire.write(revision, permit);
        return read(RgnNative.rgnPermitProtectionRevoke(handle, revision, output));
    }

    /** Commit the pending first effect in the host transaction, after all other fallible checks. */
    public Report commit(
        MovementExecution execution, Command command, Observation before, long maximumWork) {
        requireOpen();
        if (maximumWork < 0) {
            throw new IllegalArgumentException("Negative permit commit work cap");
        }
        writeKey(command);
        ExecutionWire.write(observation, before);
        return read(RgnNative.rgnPermitProtectionCommit(
            handle, NativeExecution.planHandle(execution), key, observation, maximumWork, output));
    }

    /** Complete from the observed endpoint of the pending final advance before acknowledgement. */
    public Report complete(MovementExecution execution, Command command, Observation endpoint,
        double positionTolerance, double velocityTolerance) {
        requireOpen();
        writeKey(command);
        ExecutionWire.write(observation, endpoint);
        return read(
            RgnNative.rgnPermitProtectionComplete(handle, NativeExecution.planHandle(execution),
                key, observation, positionTolerance, velocityTolerance, output));
    }

    /** The joint fallback must already have been validated and applied by the host. */
    public Report completeVerifiedStop(MovementExecution execution, Receipt result) {
        requireOpen();
        ExecutionWire.write(receipt, result);
        var coordination = MemorySegment.NULL;
        if (result.coordination().isPresent()) {
            GeometryWire.write(revision, result.coordination().orElseThrow());
            coordination = revision;
        }
        return read(RgnNative.rgnPermitProtectionCompleteVerifiedStop(
            handle, NativeExecution.planHandle(execution), receipt, coordination, output));
    }

    private void writeKey(Command command) {
        GeometryWire.write(RgnPermitEffectKey.execution(key), command.execution());
        RgnPermitEffectKey.sequence(key, command.sequence());
    }

    private Report read(int status) {
        return new Report(NativeStatus.decode(status),
            decodeState(RgnPermitProtectionReport.state(output)),
            RgnPermitProtectionReport.hasProtection(output) == 0
                ? OptionalDouble.empty()
                : OptionalDouble.of(RgnPermitProtectionReport.protectedUntil(output)),
            RgnPermitProtectionReport.work(output));
    }

    private void requireOwner() {
        if (Thread.currentThread() != owner) {
            throw new IllegalStateException("The permit protection belongs to another thread");
        }
    }

    private void requireOpen() {
        requireOwner();
        if (handle.equals(MemorySegment.NULL)) {
            throw new IllegalStateException("The permit protection is closed");
        }
    }

    @Override
    public void close() {
        requireOwner();
        if (handle.equals(MemorySegment.NULL)) {
            return;
        }
        var status = NativeStatus.decode(RgnNative.rgnPermitProtectionDestroy(handle));
        if (status != Status.READY) {
            throw new ExecutionException(status, null);
        }
        handle = MemorySegment.NULL;
        lifetime.close();
    }
    // Four closed protocol states: O(1) time, no per-read allocation.
    // Explicit native codes preserve ABI meaning independently of enum ordinal.
    private static State decodeState(int wire) {
        if (wire == RgnNative.rgnPermitIdle())
            return State.IDLE;
        if (wire == RgnNative.rgnPermitOffered())
            return State.OFFERED;
        if (wire == RgnNative.rgnPermitCommitted())
            return State.COMMITTED;
        if (wire == RgnNative.rgnPermitRetiring())
            return State.RETIRING;
        throw new LinkageError("Unknown RGN permit protection state " + wire);
    }
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.navigation;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.lang.ref.Reference;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnNavigationStopInfo;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.context.ContextWire.Payload;
import rgn.internal.transport.execution.ExecutionWire;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.execution.NavigationStop;
import rgn.support.Status;

/** Fixed owned proof. Never retains the plan/session, its arena, or any host callbacks. */
public final class NativeNavigationStop implements NavigationStop {
    private final Thread owner = Thread.currentThread();
    private final Info info;
    private MemorySegment handle;
    private boolean busy;
    private NativeNavigationStop(MemorySegment handle, Info info) {
        this.handle = handle;
        this.info = info;
    }
    static Optional<NavigationStop> capture(MemorySegment plan, Limits limits) {
        Objects.requireNonNull(limits);
        MemorySegment result = MemorySegment.NULL;
        boolean published = false;
        try (var call = Arena.ofConfined()) {
            var wire = new Payload(call, limits.maximumWireBytes());
            var output = wire.allocate(ValueLayout.ADDRESS);
            var info = RgnNavigationStopInfo.allocate(wire);
            var status = NativeStatus.decode(
                RgnNative.rgnExecutionCaptureStop(plan, limits.maximumNativeBytes(), output, info));
            result = output.get(ValueLayout.ADDRESS, 0);
            if (status == Status.ABSENT)
                return Optional.empty();
            check(status);
            var copied =
                new Info(ExecutionWire.observation(RgnNavigationStopInfo.observation(info)),
                         GeometryWire.revision(RgnNavigationStopInfo.execution(info)),
                         RgnNavigationStopInfo.retainedBytes(info), wire.used());
            var proof = new NativeNavigationStop(result, copied);
            var publication = Optional.<NavigationStop>of(proof);
            published = true;
            return publication;
        } catch (PlanningException error) {
            throw new ExecutionException(error.report().status(), error);
        } finally {
            if (!published && !result.equals(MemorySegment.NULL))
                RgnNative.rgnNavigationStopDestroy(result);
        }
    }
    private static void check(Status status) {
        if (status != Status.READY)
            throw new ExecutionException(status, null);
    }
    private void owner() {
        if (Thread.currentThread() != owner)
            throw new WrongThreadException("RGN stop proof belongs to another thread");
    }
    private void enter() {
        owner();
        if (handle.equals(MemorySegment.NULL))
            throw new IllegalStateException("RGN stop proof is closed");
        if (busy)
            throw new ExecutionException(Status.REENTRANT, null);
        busy = true;
    }
    private void leave() {
        Reference.reachabilityFence(this);
        busy = false;
    }
    public static Borrow borrow(NavigationStop proof) {
        if (!(Objects.requireNonNull(proof) instanceof NativeNavigationStop nativeProof))
            throw new IllegalArgumentException("Expected an RGN native stop proof");
        return new Borrow(nativeProof);
    }
    public static final class Borrow implements AutoCloseable {
        private NativeNavigationStop proof;
        private Borrow(NativeNavigationStop proof) {
            proof.enter();
            this.proof = proof;
        }
        public MemorySegment handle() {
            if (proof == null)
                throw new IllegalStateException("Stop borrow has ended");
            proof.owner();
            return proof.handle;
        }
        public void close() {
            if (proof == null)
                return;
            proof.owner();
            proof.leave();
            proof = null;
        }
    }
    public Info info() {
        return info;
    }
    public void close() {
        owner();
        if (handle.equals(MemorySegment.NULL))
            return;
        enter();
        try {
            check(NativeStatus.decode(RgnNative.rgnNavigationStopDestroy(handle)));
            handle = MemorySegment.NULL;
        } finally {
            leave();
        }
    }
}

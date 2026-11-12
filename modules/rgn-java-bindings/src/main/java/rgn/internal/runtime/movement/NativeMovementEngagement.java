// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.movement;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.lang.ref.Reference;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.ffm.RgnEngagementInfo;
import rgn.internal.ffm.RgnEngagementBoundsReport;
import rgn.internal.ffm.RgnNative;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.context.ContextWire.Payload;
import rgn.internal.transport.execution.ExecutionWire;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementEngagement;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.support.Status;

/** Independent snapshot and fixed slots; only the selected model adds a callback root.
 * User-owned objects captured by that model's callbacks keep their host lifetime. */
public final class NativeMovementEngagement implements MovementEngagement {
    private final Thread owner = Thread.currentThread();
    private final Arena lifetime;
    private final MemorySegment query;
    private final Info info;
    private MemorySegment handle;
    private HostMovementModel modelRoot;
    private boolean busy;
    private NativeMovementEngagement(MemorySegment handle, Arena lifetime, MemorySegment query,
                                     Info info, HostMovementModel root) {
        this.handle = handle;
        this.lifetime = lifetime;
        this.query = query;
        this.info = info;
        modelRoot = root;
    }
    public static Optional<MovementEngagement> capture(MemorySegment plan, Limits limits) {
        Objects.requireNonNull(limits);
        var lifetime = Arena.ofConfined();
        MemorySegment handle = MemorySegment.NULL;
        boolean published = false;
        try (var roots = NativeHostMovementModel.captureCallbacks()) {
            var wire = new Payload(lifetime, limits.maximumWireBytes());
            var address = wire.allocate(ValueLayout.ADDRESS);
            var facts = RgnEngagementInfo.allocate(wire);
            var query = RgnEngagementBoundsReport.allocate(wire);
            var status = NativeStatus.decode(RgnNative.rgnExecutionEngagementCapture(
                plan, limits.maximumNativeBytes(), address, facts));
            handle = address.get(ValueLayout.ADDRESS, 0);
            if (status == Status.ABSENT)
                return Optional.empty();
            check(status);
            if (handle.equals(MemorySegment.NULL))
                throw new LinkageError("Missing native engagement");
            var loan = NativeStatus.decode(RgnNative.rgnEngagementBorrowCallbacks(handle));
            if (loan != Status.READY && loan != Status.ABSENT)
                check(loan);
            var root = roots.root();
            if ((loan == Status.READY) != (root != null))
                throw new LinkageError("Native engagement callback root mismatch");
            var copied = new Info(ExecutionWire.observation(RgnEngagementInfo.observation(facts)),
                                  RgnEngagementInfo.receiptSequence(facts),
                                  RgnEngagementInfo.remaining(facts),
                                  RgnEngagementInfo.retainedBytes(facts), wire.used());
            // Fixed wire slots and one selected root: O(1) retained binding state.
            // Host data, shared model storage, allocator/VM metadata are excluded.
            var value = new NativeMovementEngagement(handle, lifetime, query, copied, root);
            var result = Optional.<MovementEngagement>of(value);
            published = true;
            return result;
        } catch (PlanningException error) {
            throw new EngagementException(error.report().status(), error);
        } finally {
            if (!published) {
                if (!handle.equals(MemorySegment.NULL))
                    RgnNative.rgnEngagementDestroy(handle);
                lifetime.close();
            }
        }
    }
    private static void check(Status status) {
        if (status != Status.READY)
            throw new EngagementException(status, null);
    }
    private void owner() {
        if (Thread.currentThread() != owner)
            throw new WrongThreadException("Engagement belongs to another thread");
    }
    private void enter() {
        owner();
        if (handle.equals(MemorySegment.NULL))
            throw new IllegalStateException("Engagement is closed");
        if (busy)
            throw new EngagementException(Status.REENTRANT, null);
        busy = true;
    }
    private void leave() {
        Reference.reachabilityFence(modelRoot);
        Reference.reachabilityFence(this);
        busy = false;
    }
    @Override
    public Info info() {
        return info;
    }
    @Override
    public BoundsResult bounds(double begin, double end, QueryLimits limits) {
        Objects.requireNonNull(limits);
        enter();
        try {
            var status = NativeStatus.decode(RgnNative.rgnEngagementBounds(
                handle, begin, end, limits.maximumWork(), limits.maximumScratchBytes(), query));
            int flag = RgnEngagementBoundsReport.hasBounds(query);
            if ((flag != 0 && flag != 1) || (flag != 0) != (status == Status.READY))
                throw new LinkageError("Invalid engagement bounds presence");
            return new BoundsResult(
                status, MovementWire.movementStatus(RgnEngagementBoundsReport.detail(query)),
                flag == 1
                    ? Optional.of(GeometryWire.bounds(RgnEngagementBoundsReport.bounds(query)))
                    : Optional.empty(),
                RgnEngagementBoundsReport.work(query), RgnEngagementBoundsReport.peakBytes(query));
        } finally {
            leave();
        }
    }
    @Override
    public void close() {
        owner();
        if (handle.equals(MemorySegment.NULL))
            return;
        enter();
        try {
            check(NativeStatus.decode(RgnNative.rgnEngagementDestroy(handle)));
            handle = MemorySegment.NULL;
            lifetime.close();
            modelRoot = null;
        } finally {
            leave();
        }
    }
}

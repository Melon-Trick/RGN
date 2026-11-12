// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.preparation;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.ref.Reference;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.ffm.RgnMovementPreparationReport;
import rgn.internal.ffm.RgnMovementSamplingReport;
import rgn.internal.ffm.RgnNative;
import rgn.internal.runtime.movement.NativeMovementModel;
import rgn.internal.runtime.movement.NativeHostMovementModel;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.context.ContextWire.Payload;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.internal.transport.preparation.PreparedMovementWire;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementWorld;
import rgn.movement.MovementStatus;
import rgn.movement.MovementRefusal;
import rgn.motion.following.OrientedFollowing.PoseSampler;
import rgn.movement.preparation.PreparedMovement;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.support.Status;
import static java.lang.foreign.ValueLayout.ADDRESS;

/** Owner of one native candidate and its host stubs; no preparation algorithm. */
public final class NativePreparedMovement implements PreparedMovement {
    private final Thread owner = Thread.currentThread();
    private final Arena lifetime;
    private final HostCallbacks callbacks;
    private MemorySegment handle;
    private HostMovementModel modelRoot;
    private boolean busy;
    private NativePreparedMovement(MemorySegment handle, Arena lifetime, HostCallbacks callbacks,
                                   HostMovementModel root) {
        this.handle = handle;
        this.lifetime = lifetime;
        this.callbacks = callbacks;
        modelRoot = root;
    }
    private static Report unavailable(Status status, long wireBytes) {
        return new Report(status, MovementStatus.UNAVAILABLE, MovementRefusal.NONE,
                          Optional.empty(), Optional.empty(), new Statistics(0, 0), 0, wireBytes);
    }
    private static void check(Status status) {
        if (status != Status.READY)
            throw new PreparedException(status);
    }
    public static Result prepare(Request request, MovementWorld world) {
        Objects.requireNonNull(request);
        Objects.requireNonNull(world);
        var lifetime = Arena.ofConfined();
        MemorySegment handle = MemorySegment.NULL;
        boolean published = false;
        try (var model = NativeMovementModel.borrow(request.model());
             var call = Arena.ofConfined()) {
            var root = model.root();
            var diagnostics = NativeHostMovementModel.diagnostics(root);
            var callbacks =
                new HostCallbacks(null, diagnostics == null ? null : diagnostics::failure,
                                  diagnostics == null ? null : diagnostics::clearFailure);
            callbacks.clearFailure();
            PoseSampler pose;
            try {
                pose = world.poseSampler();
            } catch (Throwable error) {
                return new Result(unavailable(Status.CALLBACK_FAILURE, 0), Optional.empty(),
                                  Optional.of(error));
            }
            var wire = new Payload(call, request.limits().maximumWireBytes());
            try {
                var input = PreparedMovementWire.input(wire, request, model.handle());
                var host = PreparedMovementWire.world(wire, lifetime, callbacks, world, pose,
                                                      request.limits().maximumCallbackWireBytes());
                var report = RgnMovementPreparationReport.allocate(wire);
                var address = wire.allocate(ADDRESS);
                var status =
                    NativeStatus.decode(RgnNative.rgnPrepareMovement(input, host, address, report));
                handle = address.get(ADDRESS, 0);
                var facts = PreparedMovementWire.report(status, report, wire.used());
                var cause = Optional.ofNullable(callbacks.failure());
                if (status != Status.READY)
                    return new Result(facts, Optional.empty(), cause);
                if (handle.equals(MemorySegment.NULL))
                    throw new LinkageError("Missing native candidate");
                // One selected original stub root, not a closable capture wrapper.
                // O(1) retained Java refs/stubs; shared model/host/VM costs excluded.
                var result = new Result(
                    facts,
                    Optional.of(new NativePreparedMovement(handle, lifetime, callbacks, root)),
                    cause);
                published = true;
                return result;
            } catch (PlanningException error) {
                return new Result(unavailable(error.report().status(), wire.used()),
                                  Optional.empty(), Optional.ofNullable(callbacks.failure()));
            }
        } finally {
            if (!published) {
                if (!handle.equals(MemorySegment.NULL))
                    check(NativeStatus.decode(RgnNative.rgnPreparedMovementDestroy(handle)));
                lifetime.close();
            }
        }
    }
    private void requireOwner() {
        if (Thread.currentThread() != owner)
            throw new WrongThreadException("Prepared movement belongs to another thread");
    }
    private void enter(boolean reset) {
        requireOwner();
        if (handle.equals(MemorySegment.NULL))
            throw new IllegalStateException("Prepared movement is closed");
        if (busy)
            throw new PreparedException(Status.REENTRANT);
        if (reset)
            callbacks.clearFailure();
        busy = true;
    }
    private void leave() {
        busy = false;
        Reference.reachabilityFence(modelRoot);
    }
    @Override
    public Report inspect(long maximumWireBytes) {
        if (maximumWireBytes < 0)
            throw new IllegalArgumentException("Negative wire quota");
        enter(false);
        try (var call = Arena.ofConfined()) {
            var wire = new Payload(call, maximumWireBytes);
            try {
                var report = RgnMovementPreparationReport.allocate(wire);
                var status =
                    NativeStatus.decode(RgnNative.rgnPreparedMovementInspect(handle, report));
                check(status);
                return PreparedMovementWire.report(status, report, wire.used());
            } catch (PlanningException error) {
                throw new PreparedException(error.report().status());
            }
        } finally {
            leave();
        }
    }
    @Override
    public Sampling sample(double elapsed, SamplingLimits limits) {
        Objects.requireNonNull(limits);
        enter(true);
        try (var call = Arena.ofConfined()) {
            var wire = new Payload(call, limits.maximumWireBytes());
            try {
                var output = RgnMovementSamplingReport.allocate(wire);
                var status = NativeStatus.decode(RgnNative.rgnPreparedMovementSample(
                    handle, elapsed, limits.work(), limits.scratchBytes(), output));
                return PreparedMovementWire.sampling(status, output, wire.used(),
                                                     callbacks.failure());
            } catch (PlanningException error) {
                return new Sampling(error.report().status(), MovementStatus.UNAVAILABLE,
                                    Optional.empty(), new Statistics(0, 0), wire.used(),
                                    Optional.ofNullable(callbacks.failure()));
            }
        } finally {
            leave();
        }
    }
    @Override
    public void close() {
        requireOwner();
        if (handle.equals(MemorySegment.NULL))
            return;
        enter(false);
        try {
            check(NativeStatus.decode(RgnNative.rgnPreparedMovementDestroy(handle)));
            handle = MemorySegment.NULL;
            lifetime.close();
            modelRoot = null;
        } finally {
            leave();
        }
    }
}

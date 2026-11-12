// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.movement;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.ref.Reference;
import java.util.Objects;
import java.util.List;
import java.util.ArrayList;
import java.util.IdentityHashMap;
import java.util.function.IntSupplier;
import java.util.function.LongToIntFunction;
import java.util.Optional;
import rgn.internal.ffm.RgnMovementModelReport;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSampledMove;
import rgn.internal.ffm.RgnSampledStep;
import rgn.internal.ffm.RgnSteeringKey;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.runtime.movement.catalogue.NativeMovementCatalogue;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.context.ContextWire.Payload;
import rgn.internal.transport.movement.MovementCatalogueWire;
import rgn.internal.transport.steering.SteeringWire;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementModel;
import rgn.movement.MovementStatus;
import rgn.movement.SampledMovement;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan.Report;
import rgn.support.Revision;
import rgn.support.Status;
import static java.lang.foreign.ValueLayout.ADDRESS;

/** Common Java owner of the common C model handle; no model algorithm lives here. */
public sealed class NativeMovementModel implements MovementModel permits NativeHostMovementModel {
    private final Thread owner = Thread.currentThread();
    protected final Arena lifetime;
    private final MemorySegment handle;
    private final Info info;
    protected final long creationBytes;
    private HostMovementModel callbackRoot;
    private boolean closed, busy;
    protected NativeMovementModel(Arena lifetime, MemorySegment handle, Info info,
                                  long creationBytes, HostMovementModel root) {
        this.lifetime = lifetime;
        this.handle = handle;
        this.info = info;
        this.creationBytes = creationBytes;
        callbackRoot = root;
    }
    protected final void requireOwner() {
        if (Thread.currentThread() != owner)
            throw new WrongThreadException("Movement model belongs to another thread");
    }
    private void requireOpen() {
        requireOwner();
        if (closed)
            throw new IllegalStateException("Movement model is closed");
    }
    protected static void check(int code) {
        var status = NativeStatus.decode(code);
        if (status != Status.READY)
            throw new PlanningException(new Report(status, 0, 0, 0, 0), null);
    }
    public static MemorySegment handle(MovementModel model) {
        var value = nativeModel(model);
        value.requireOpen();
        return value.handle;
    }
    private static NativeMovementModel nativeModel(MovementModel model) {
        if (!(Objects.requireNonNull(model) instanceof NativeMovementModel value))
            throw new IllegalArgumentException("An RGN-created movement model is required");
        return value;
    }
    public static Borrow borrow(MovementModel model) { return new Borrow(nativeModel(model)); }
    public static final class Borrow implements AutoCloseable {
        private NativeMovementModel value;
        private Borrow(NativeMovementModel value) {
            value.requireOpen();
            if (value.busy)
                check(NativeStatus.encode(Status.REENTRANT));
            value.busy = true;
            this.value = value;
        }
        public MemorySegment handle() {
            if (value == null)
                throw new IllegalStateException("Model borrow ended");
            value.requireOpen();
            return value.handle;
        }
        public HostMovementModel root() {
            handle();
            return value instanceof HostMovementModel host ? host : value.callbackRoot;
        }
        @Override
        public void close() {
            if (value == null)
                return;
            value.requireOpen();
            value.busy = false;
            Reference.reachabilityFence(value.callbackRoot);
            value = null;
        }
    }
    @Override
    public final Info info() {
        return info;
    }
    @Override
    public final void close() {
        requireOwner();
        if (closed)
            return;
        if (busy)
            check(NativeStatus.encode(Status.REENTRANT));
        check(RgnNative.rgnMovementModelDestroy(handle));
        lifetime.close();
        callbackRoot = null;
        closed = true;
    }
    protected static Info info(MemorySegment value, long wireBytes) {
        return new Info(GeometryWire.revision(RgnMovementModelReport.model(value)),
                        MovementWire.movementStatus(RgnMovementModelReport.detail(value)),
                        RgnMovementModelReport.work(value),
                        RgnMovementModelReport.conversionPeakBytes(value),
                        RgnMovementModelReport.handleBytes(value), wireBytes);
    }
    private static Info unavailable(long wireBytes) {
        return new Info(new Revision(0, 0), MovementStatus.UNAVAILABLE, 0, 0, 0, wireBytes);
    }
    private static HostMovementModel root(MemorySegment handle) {
        return callbackRoot(() -> RgnNative.rgnMovementModelBorrowCallbacks(handle));
    }
    private static HostMovementModel callbackRoot(IntSupplier loan) {
        try (var capture = NativeHostMovementModel.captureCallbacks()) {
            var status = NativeStatus.decode(loan.getAsInt());
            if (status != Status.ABSENT && status != Status.READY)
                check(NativeStatus.encode(status));
            var root = capture.root();
            if ((status == Status.READY) != (root != null))
                throw new LinkageError("Model callback root mismatch");
            return root;
        }
    }
    /** Capture actual immutable native slots, never resolve model keys in Java. */
    public static List<HostMovementModel> captureRoots(long count, LongToIntFunction loan) {
        if (count < 0 || count > Integer.MAX_VALUE)
            check(NativeStatus.encode(Status.MEMORY_LIMIT));
        // N native-bounded slots, H distinct callback capsules: expected O(N)
        // time and O(H) temporary/retained refs, including the final immutable copy.
        // Identity hashing never calls host equals/hashCode. Stub/VM/native costs
        // are separate; no registry, model clone or algorithm grant is created.
        var seen = new IdentityHashMap<HostMovementModel, Boolean>();
        var roots = new ArrayList<HostMovementModel>();
        for (long index = 0; index < count; ++index) {
            final long slot = index;
            var root = callbackRoot(() -> loan.applyAsInt(slot));
            if (root != null && seen.put(root, Boolean.TRUE) == null)
                roots.add(root);
        }
        return List.copyOf(roots);
    }
    public static Build capture(MovementCatalogue catalogue, String key, CaptureLimits limits) {
        Objects.requireNonNull(key);
        Objects.requireNonNull(limits);
        var lifetime = Arena.ofConfined();
        MemorySegment handle = MemorySegment.NULL;
        boolean published = false;
        try (var access = NativeMovementCatalogue.borrow(catalogue);
             var call = Arena.ofConfined()) {
            var wire = new SteeringWire(call, limits.maximumWireBytes(), limits.maximumKeyBytes());
            try {
                var name = RgnSteeringKey.allocate(wire);
                MovementCatalogueWire.key(wire, name, key, limits.maximumKeyBytes());
                var output = RgnMovementModelReport.allocate(wire);
                var address = wire.allocate(ADDRESS);
                var status = NativeStatus.decode(RgnNative.rgnMovementCatalogueCaptureModel(
                    access.handle(), name, limits.maximumKeyBytes(), limits.maximumHandleBytes(),
                    address, output));
                handle = address.get(ADDRESS, 0);
                var facts = info(output, wire.used());
                if (status != Status.READY)
                    return new Build(status, facts, Optional.empty());
                if (handle.equals(MemorySegment.NULL))
                    throw new LinkageError("Missing native model");
                var result =
                    new Build(status, facts,
                              Optional.of(new NativeMovementModel(
                                  lifetime, handle, facts, facts.handleBytes(), root(handle))));
                published = true;
                return result;
            } catch (SteeringWire.Failure error) {
                return new Build(error.status, unavailable(wire.used()), Optional.empty());
            }
        } finally {
            if (!published) {
                if (!handle.equals(MemorySegment.NULL))
                    check(RgnNative.rgnMovementModelDestroy(handle));
                lifetime.close();
            }
        }
    }
    public static Build sampled(Revision world, long body, SampledMovement trace, Limits limits) {
        Objects.requireNonNull(world);
        Objects.requireNonNull(trace);
        Objects.requireNonNull(limits);
        var lifetime = Arena.ofConfined();
        MemorySegment handle = MemorySegment.NULL;
        boolean published = false;
        try (var call = Arena.ofConfined()) {
            var wire = new Payload(call, limits.maximumWireBytes());
            try {
                var input = RgnSampledMove.allocate(wire);
                var output = RgnMovementModelReport.allocate(wire);
                var address = wire.allocate(ADDRESS);
                int count = trace.steps().size();
                var steps = RgnSampledStep.allocateArray(count, wire);
                int index = 0;
                for (var step : trace.steps())
                    MovementWire.write(RgnSampledStep.asSlice(steps, index++), step);
                MovementWire.requireSize(index, count);
                MovementWire.write(input, trace, 0, count);
                var source = RgnRevision.allocate(wire);
                GeometryWire.write(source, world);
                var status = NativeStatus.decode(RgnNative.rgnSampledMovementModelCreate(
                    input, steps, count, source, body, limits.work(), limits.conversionBytes(),
                    limits.maximumHandleBytes(), address, output));
                handle = address.get(ADDRESS, 0);
                var facts = info(output, wire.used());
                if (status != Status.READY)
                    return new Build(status, facts, Optional.empty());
                if (handle.equals(MemorySegment.NULL))
                    throw new LinkageError("Missing native trace");
                var result = new Build(status, facts,
                                       Optional.of(new NativeMovementModel(
                                           lifetime, handle, facts, facts.handleBytes(), null)));
                published = true;
                return result;
            } catch (PlanningException error) {
                return new Build(error.report().status(), unavailable(wire.used()),
                                 Optional.empty());
            }
        } finally {
            if (!published) {
                if (!handle.equals(MemorySegment.NULL))
                    check(RgnNative.rgnMovementModelDestroy(handle));
                lifetime.close();
            }
        }
    }
}

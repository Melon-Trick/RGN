// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.smoothing;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSmoothingRegistryReport;
import rgn.internal.transport.CallbackStatus;
import rgn.internal.transport.NativeStatus;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.internal.transport.smoothing.SmoothingRegistryWire;
import rgn.internal.transport.smoothing.SmoothingWire;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.smoothing.SmoothingPass;
import rgn.motion.smoothing.SmoothingRegistry;
import rgn.support.Status;
import static java.lang.foreign.ValueLayout.ADDRESS;

/** Native registry lifetime and scoped callback sink, never an algorithm owner in Java. */
public final class NativeSmoothingRegistry implements SmoothingRegistry {
    private final Thread owner = Thread.currentThread();
    private final Limits limits;
    private final ArrayList<Arena> stubs = new ArrayList<>(0);
    private MemorySegment handle;
    private Report latest;
    private boolean busy;
    private CallbackStatus sink;
    private NativeSmoothingRegistry(MemorySegment handle, Limits limits, Report report) {
        this.handle = handle;
        this.limits = limits;
        latest = report;
    }
    public static Build create(Limits limits) {
        try (var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, limits.maximumWireBytes(), limits.maximumKeyBytes());
            try {
                var input = SmoothingRegistryWire.input(wire, limits);
                var output = RgnSmoothingRegistryReport.allocate(wire);
                var address = wire.allocate(ADDRESS);
                var status = NativeStatus.decode(
                    RgnNative.rgnSmoothingRegistryCreate(input, address, output));
                var handle = address.get(ADDRESS, 0);
                boolean retained = false;
                try {
                    var report = SmoothingRegistryWire.report(status, output, wire.used());
                    if (status != Status.READY)
                        return new Build(report, Optional.empty());
                    if (handle.equals(MemorySegment.NULL))
                        throw new LinkageError("No native smoothing registry");
                    var result = new Build(
                        report, Optional.of(new NativeSmoothingRegistry(handle, limits, report)));
                    retained = true;
                    return result;
                } finally {
                    if (!retained && !handle.equals(MemorySegment.NULL))
                        RgnNative.rgnSmoothingRegistryDestroy(handle);
                }
            } catch (SteeringWire.Failure refused) {
                return new Build(new Report(refused.status, 0, 0, 0, 0, wire.used()),
                                 Optional.empty());
            }
        }
    }
    private void requireOpen() {
        if (Thread.currentThread() != owner)
            throw new RegistryException(Status.WRONG_THREAD);
        if (handle.equals(MemorySegment.NULL))
            throw new IllegalStateException("Smoothing registry is closed");
    }
    private Report refused(Status status, long wireBytes) {
        return new Report(status, latest.strategies(), latest.keyBytes(), latest.logicalBytes(),
                          latest.work(), wireBytes);
    }
    @Override
    public Report add(String key, SmoothingPass.Strategy strategy) {
        Objects.requireNonNull(key);
        Objects.requireNonNull(strategy);
        try (var access = borrow(this); var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, limits.maximumWireBytes(), limits.maximumKeyBytes());
            Arena candidate = null;
            boolean retained = false;
            try {
                var output = RgnSmoothingRegistryReport.allocate(wire);
                var name = SmoothingRegistryWire.key(wire, key, limits.maximumWireBytes());
                candidate = Arena.ofConfined();
                var callback = SmoothingWire.callback(candidate, this::failed, strategy);
                // N accepted entries retain O(N) stub owners. Reserve before C
                // publication; adopting a successful callback cannot allocate.
                // VM arenas/upcall metadata are outside native logical bytes.
                stubs.ensureCapacity(Math.addExact(stubs.size(), 1));
                var status = NativeStatus.decode(RgnNative.rgnSmoothingRegistryAdd(
                    access.handle(), name, callback, MemorySegment.NULL, output));
                if (status == Status.READY) {
                    stubs.add(candidate);
                    retained = true;
                }
                if (status == Status.REENTRANT || status == Status.WRONG_THREAD)
                    return refused(status, wire.used());
                latest = SmoothingRegistryWire.report(status, output, wire.used());
                return latest;
            } catch (SteeringWire.Failure error) {
                return refused(error.status, wire.used());
            } catch (SearchException error) {
                return refused(error.status(), wire.used());
            } finally {
                if (!retained && candidate != null)
                    candidate.close();
            }
        }
    }
    private int failed(Throwable error) {
        return sink == null ? RgnNative.rgnCallbackFailure() : sink.failed(error);
    }
    @Override
    public Report inspect() {
        try (var access = borrow(this); var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, limits.maximumWireBytes(), limits.maximumKeyBytes());
            try {
                var output = RgnSmoothingRegistryReport.allocate(wire);
                var status = NativeStatus.decode(
                    RgnNative.rgnSmoothingRegistryInspect(access.handle(), output));
                if (status == Status.REENTRANT || status == Status.WRONG_THREAD)
                    return refused(status, wire.used());
                latest = SmoothingRegistryWire.report(status, output, wire.used());
                return latest;
            } catch (SteeringWire.Failure error) {
                return refused(error.status, wire.used());
            }
        }
    }
    @Override
    public void close() {
        if (Thread.currentThread() != owner)
            throw new RegistryException(Status.WRONG_THREAD);
        if (handle.equals(MemorySegment.NULL))
            return;
        if (busy)
            throw new RegistryException(Status.REENTRANT);
        var status = NativeStatus.decode(RgnNative.rgnSmoothingRegistryDestroy(handle));
        if (status != Status.READY)
            throw new RegistryException(status);
        handle = MemorySegment.NULL;
        for (var arena : stubs)
            arena.close();
        stubs.clear();
    }
    public static Borrow borrow(SmoothingRegistry registry) {
        if (!(Objects.requireNonNull(registry) instanceof NativeSmoothingRegistry value))
            throw new IllegalArgumentException("Unknown smoothing registry implementation");
        return new Borrow(value);
    }
    public static final class Borrow implements AutoCloseable {
        private NativeSmoothingRegistry registry;
        private Borrow(NativeSmoothingRegistry value) {
            value.requireOpen();
            if (value.busy)
                throw new RegistryException(Status.REENTRANT);
            registry = value;
            value.busy = true;
        }
        private NativeSmoothingRegistry active() {
            if (registry == null)
                throw new IllegalStateException("Smoothing registry borrow ended");
            registry.requireOpen();
            return registry;
        }
        public MemorySegment handle() {
            return active().handle;
        }
        public void bind(CallbackStatus value) {
            active().sink = Objects.requireNonNull(value);
        }
        @Override
        public void close() {
            if (registry == null)
                return;
            var value = active();
            value.sink = null;
            value.busy = false;
            registry = null;
        }
    }
}

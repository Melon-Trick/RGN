// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.search;

import java.lang.WrongThreadException;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.util.ArrayList;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.ffm.RgnSearchKey;
import rgn.internal.ffm.RgnSearchRegistryInput;
import rgn.internal.ffm.RgnSearchRegistryReport;
import rgn.internal.ffm.RgnSearchDelegationLimits;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.search.SearchCallbackState;
import rgn.internal.transport.search.SearchCallbackState.Diagnostic;
import rgn.internal.transport.search.SearchWire;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.search.SearchRegistry.Limits;
import rgn.navigation.search.SearchRegistry.Report;
import rgn.navigation.search.SearchRegistry.DelegationLimits;
import rgn.support.Status;

/** Shared registry ownership/protocol; concrete families supply C calls and definitions. */
public abstract class NativeRegistryOwner<A> implements AutoCloseable {
    private final Thread owner = Thread.currentThread();
    protected final Limits limits;
    protected final SearchCallbackState.Slots slots;
    private final ArrayList<Arena> stubs = new ArrayList<>(0);
    private MemorySegment handle = MemorySegment.NULL;
    private Report latest;
    private Diagnostic active;
    private boolean busy;
    protected NativeRegistryOwner(Limits limits) {
        this.limits = limits;
        slots = new SearchCallbackState.Slots(limits.maximumLiveQueries());
    }
    protected abstract int createHandle(MemorySegment input, MemorySegment delegation, MemorySegment address, MemorySegment report);
    protected abstract int addHandle(MemorySegment handle, MemorySegment key, MemorySegment definition, MemorySegment report);
    protected abstract int inspectHandle(MemorySegment handle, MemorySegment report);
    protected abstract int destroyHandle(MemorySegment handle);
    protected abstract MemorySegment definition(A algorithm, SearchWire.Payload wire, Arena stubs);
    protected final Report initialize(DelegationLimits delegation) {
        var result = this;
        boolean transferred = false;
        try (var arena = Arena.ofConfined()) {
            var wire = new SearchWire.Payload(arena, limits.maximumWireBytes());
            try {
                var input = RgnSearchRegistryInput.allocate(wire);
                var output = RgnSearchRegistryReport.allocate(wire);
                var address = wire.allocate(ValueLayout.ADDRESS);
                RgnSearchRegistryInput.maximumStrategies(input, limits.maximumStrategies());
                RgnSearchRegistryInput.maximumKeyBytes(input, limits.maximumKeyBytes());
                RgnSearchRegistryInput.work(input, limits.work());
                Status status;
                try {
                    if (delegation == null) status = NativeStatus.decode(createHandle(input, MemorySegment.NULL, address, output));
                    else {
                        var config = RgnSearchDelegationLimits.allocate(wire);
                        RgnSearchDelegationLimits.maximumQueries(config, delegation.maximumQueries());
                        RgnSearchDelegationLimits.maximumDepth(config, delegation.maximumDepth());
                        RgnSearchDelegationLimits.maximumKeyBytes(config, delegation.maximumKeyBytes());
                        status = NativeStatus.decode(createHandle(input, config, address, output));
                    }
                }
                finally { result.handle = address.get(ValueLayout.ADDRESS, 0); }
                result.latest = result.capture(status, output, wire.used());
                if (status != Status.READY) return result.latest;
                if (result.handle.address() == 0) throw new LinkageError("Missing native search registry");
                transferred = true;
                return result.latest;
            } catch (SearchException refusal) {
                return result.refusal(refusal.status(), wire.used());
            }
        } finally {
            if (!transferred && result.handle.address() != 0) {
                destroyHandle(result.handle); result.handle = MemorySegment.NULL;
            }
        }
    }
    private void requireOwner() {
        if (Thread.currentThread() != owner) throw new WrongThreadException("Search registry belongs to another thread");
    }
    private void requireOpen() {
        requireOwner();
        if (handle.address() == 0) throw new IllegalStateException("Search registry is closed");
    }
    private void enter() {
        requireOpen();
        if (busy) throw new SearchException(Status.REENTRANT);
        busy = true;
    }
    private Report refusal(Status status, long bytes) {
        return new Report(status, latest == null ? 0 : latest.strategies(), latest == null ? 0 : latest.keyBytes(),
            latest == null ? 0 : latest.work(), latest == null ? 0 : latest.handleBytes(),
            latest == null ? 0 : latest.nativeRetirementFailures(), slots.live(), slots.retirements(),
            Optional.ofNullable(slots.retirementFailure()), bytes);
    }
    private Report capture(Status status, MemorySegment output, long bytes) {
        if (RgnSearchRegistryReport.handleBytes(output) == 0) return refusal(status, bytes);
        latest = new Report(status, RgnSearchRegistryReport.strategies(output), RgnSearchRegistryReport.keyBytes(output),
            RgnSearchRegistryReport.work(output), RgnSearchRegistryReport.handleBytes(output),
            RgnSearchRegistryReport.retirementFailures(output), slots.live(), slots.retirements(),
            Optional.ofNullable(slots.retirementFailure()), bytes);
        return latest;
    }
    protected final Diagnostic diagnostic() { return active != null ? active : new Diagnostic(); }
    protected final Report addOwned(String key, A algorithm) {
        Objects.requireNonNull(key);
        Objects.requireNonNull(algorithm);
        enter();
        try (var arena = Arena.ofConfined()) {
            var wire = new SearchWire.Payload(arena, limits.maximumWireBytes());
            var candidate = Arena.ofConfined();
            boolean retained = false;
            try {
                var name = RgnSearchKey.allocate(wire);
                wire.key(name, key, Long.MAX_VALUE);
                var definition = definition(algorithm, wire, candidate);
                var output = RgnSearchRegistryReport.allocate(wire);
                // N registered definitions: O(N) stub roots. Reserve the Java slot
                // before C publication, then adopt without allocation. VM and
                // allocator costs remain separate from native setup quotas.
                stubs.ensureCapacity(Math.addExact(stubs.size(), 1));
                var status = NativeStatus.decode(addHandle(handle, name, definition, output));
                if (status == Status.READY) { stubs.add(candidate); retained = true; }
                return capture(status, output, wire.used());
            } catch (SearchException refusal) {
                return refusal(refusal.status(), wire.used());
            } finally { if (!retained) candidate.close(); }
        } finally { busy = false; }
    }
    public final Report inspect() {
        enter();
        try (var arena = Arena.ofConfined()) {
            var wire = new SearchWire.Payload(arena, limits.maximumWireBytes());
            try {
                var output = RgnSearchRegistryReport.allocate(wire);
                return capture(NativeStatus.decode(inspectHandle(handle, output)), output, wire.used());
            } catch (SearchException refusal) { return refusal(refusal.status(), wire.used()); }
        } finally { busy = false; }
    }
    public final Optional<Throwable> retirementFailure() {
        requireOwner();
        return Optional.ofNullable(slots.retirementFailure());
    }
    protected final Access access(Diagnostic diagnostic) { return new Access(this, Objects.requireNonNull(diagnostic)); }
    protected static final class Access implements AutoCloseable {
        private NativeRegistryOwner<?> registry;
        private final Diagnostic diagnostic;
        private Access(NativeRegistryOwner<?> registry, Diagnostic diagnostic) {
            registry.enter(); this.registry = registry; this.diagnostic = diagnostic; registry.active = diagnostic;
        }
        private NativeRegistryOwner<?> active() {
            if (registry == null) throw new IllegalStateException("Search registry borrow has ended");
            registry.requireOpen(); return registry;
        }
        public MemorySegment handle() { return active().handle; }
        public Diagnostic diagnostic() { active(); return diagnostic; }
        public void close() {
            if (registry == null) return;
            registry.requireOwner(); registry.active = null; registry.busy = false; registry = null;
        }
    }
    @Override public void close() {
        requireOwner();
        if (handle.address() == 0) return;
        enter();
        try {
            var status = NativeStatus.decode(destroyHandle(handle));
            if (status != Status.READY) throw new SearchException(status);
            handle = MemorySegment.NULL;
            for (var arena : stubs) arena.close();
            stubs.clear();
            stubs.trimToSize();
        } finally { busy = false; }
    }
}

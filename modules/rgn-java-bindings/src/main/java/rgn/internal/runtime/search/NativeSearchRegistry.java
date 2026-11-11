// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.search;

import java.lang.WrongThreadException;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.util.ArrayList;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSearchKey;
import rgn.internal.ffm.RgnSearchRegistryInput;
import rgn.internal.ffm.RgnSearchRegistryReport;
import rgn.internal.ffm.RgnSearchDelegationLimits;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.search.SearchAlgorithmWire;
import rgn.internal.transport.search.SearchAlgorithmWire.Diagnostic;
import rgn.internal.transport.search.SearchWire;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.SearchSpace;
import rgn.support.Status;

/** Owns native registry/stub lifetimes; every query still uses NativeSearchQuery. */
public final class NativeSearchRegistry implements SearchRegistry {
    private final Thread owner = Thread.currentThread();
    private final Limits limits;
    private final SearchAlgorithmWire.Slots slots;
    private final ArrayList<Arena> stubs = new ArrayList<>(0);
    private MemorySegment handle = MemorySegment.NULL;
    private Report latest;
    private Diagnostic active;
    private boolean busy;
    private NativeSearchRegistry(Limits limits) {
        this.limits = limits;
        slots = new SearchAlgorithmWire.Slots(limits.maximumLiveQueries());
    }
    public static Build create(Limits limits) {
        return create(limits, null);
    }
    public static Build create(Limits limits, DelegationLimits delegation) {
        var result = new NativeSearchRegistry(limits);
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
                    if (delegation == null) status = NativeStatus.decode(RgnNative.rgnSearchRegistryCreate(input, address, output));
                    else {
                        var config = RgnSearchDelegationLimits.allocate(wire);
                        RgnSearchDelegationLimits.maximumQueries(config, delegation.maximumQueries());
                        RgnSearchDelegationLimits.maximumDepth(config, delegation.maximumDepth());
                        RgnSearchDelegationLimits.maximumKeyBytes(config, delegation.maximumKeyBytes());
                        status = NativeStatus.decode(RgnNative.rgnSearchRegistryCreateWithDelegation(input, config, address, output));
                    }
                }
                finally { result.handle = address.get(ValueLayout.ADDRESS, 0); }
                result.latest = result.capture(status, output, wire.used());
                if (status != Status.READY) return new Build(result.latest, Optional.empty());
                if (result.handle.address() == 0) throw new LinkageError("Missing native search registry");
                var published = new Build(result.latest, Optional.of(result));
                transferred = true;
                return published;
            } catch (SearchException refusal) {
                return new Build(result.refusal(refusal.status(), wire.used()), Optional.empty());
            }
        } finally {
            if (!transferred && result.handle.address() != 0) RgnNative.rgnSearchRegistryDestroy(result.handle);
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
    private Diagnostic diagnostic() { return active != null ? active : new Diagnostic(); }
    @Override public Report add(String key, SearchAlgorithm algorithm) {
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
                var bridge = new SearchAlgorithmWire(algorithm, slots, limits.maximumCallbackBytes(), this::diagnostic);
                var definition = bridge.definition(wire, candidate);
                var output = RgnSearchRegistryReport.allocate(wire);
                // N registered definitions: O(N) stub roots. Reserve the Java slot
                // before C publication, then adopt without allocation. VM and
                // allocator costs remain separate from native setup quotas.
                stubs.ensureCapacity(Math.addExact(stubs.size(), 1));
                var status = NativeStatus.decode(RgnNative.rgnSearchRegistryAdd(handle, name, definition, output));
                if (status == Status.READY) { stubs.add(candidate); retained = true; }
                return capture(status, output, wire.used());
            } catch (SearchException refusal) {
                return refusal(refusal.status(), wire.used());
            } finally { if (!retained) candidate.close(); }
        } finally { busy = false; }
    }
    @Override public Report inspect() {
        enter();
        try (var arena = Arena.ofConfined()) {
            var wire = new SearchWire.Payload(arena, limits.maximumWireBytes());
            try {
                var output = RgnSearchRegistryReport.allocate(wire);
                return capture(NativeStatus.decode(RgnNative.rgnSearchRegistryInspect(handle, output)), output, wire.used());
            } catch (SearchException refusal) { return refusal(refusal.status(), wire.used()); }
        } finally { busy = false; }
    }
    @Override public Optional<Throwable> retirementFailure() {
        requireOwner();
        return Optional.ofNullable(slots.retirementFailure());
    }
    @Override public SearchQuery.Build open(SearchSpace source, SearchQuery.Request request) {
        Objects.requireNonNull(source);
        Objects.requireNonNull(request);
        try (var access = borrow(this)) { return NativeSearchQuery.open(source, request, access); }
    }
    public static Borrow borrow(SearchRegistry registry) {
        return borrow(registry, new Diagnostic());
    }
    public static Borrow borrow(SearchRegistry registry, Diagnostic diagnostic) {
        if (!(registry instanceof NativeSearchRegistry nativeRegistry))
            throw new IllegalArgumentException("An RGN-built search registry is required");
        return new Borrow(nativeRegistry, Objects.requireNonNull(diagnostic));
    }
    public static final class Borrow implements AutoCloseable {
        private NativeSearchRegistry registry;
        private final Diagnostic diagnostic;
        private Borrow(NativeSearchRegistry registry, Diagnostic diagnostic) {
            registry.enter();
            this.registry = registry;
            this.diagnostic = diagnostic;
            registry.active = diagnostic;
        }
        private NativeSearchRegistry active() {
            if (registry == null) throw new IllegalStateException("Search registry borrow has ended");
            registry.requireOpen();
            return registry;
        }
        public MemorySegment handle() { return active().handle; }
        public NativeSearchRegistry root() { return active(); }
        public Diagnostic diagnostic() { active(); return diagnostic; }
        @Override public void close() {
            if (registry == null) return;
            registry.requireOwner();
            registry.active = null;
            registry.busy = false;
            registry = null;
        }
    }
    @Override public void close() {
        requireOwner();
        if (handle.address() == 0) return;
        enter();
        try {
            var status = NativeStatus.decode(RgnNative.rgnSearchRegistryDestroy(handle));
            if (status != Status.READY) throw new SearchException(status);
            handle = MemorySegment.NULL;
            for (var arena : stubs) arena.close();
            stubs.clear();
            stubs.trimToSize();
        } finally { busy = false; }
    }
}

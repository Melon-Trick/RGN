// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.search;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.ffm.RgnNative;
import rgn.internal.transport.search.IncrementalAlgorithmWire;
import rgn.internal.transport.search.SearchCallbackState.Diagnostic;
import rgn.internal.transport.search.SearchWire;
import rgn.navigation.search.IncrementalAlgorithm;
import rgn.navigation.search.IncrementalQuery;
import rgn.navigation.search.IncrementalRegistry;
import rgn.navigation.search.RevisableSearchGraph;
import rgn.navigation.search.SearchRegistry;
import rgn.support.Status;

/** Incremental-family adapter over the same registry ownership protocol. */
public final class NativeIncrementalRegistry extends NativeRegistryOwner<NativeIncrementalRegistry.Registration> implements IncrementalRegistry {
    record Registration(IncrementalAlgorithm.Capabilities capabilities, IncrementalAlgorithm algorithm) {}
    private NativeIncrementalRegistry(SearchRegistry.Limits limits) { super(limits); }
    public static Build create(SearchRegistry.Limits limits, SearchRegistry.DelegationLimits delegation) {
        var result = new NativeIncrementalRegistry(limits);
        boolean transferred = false;
        try {
            var report = result.initialize(delegation);
            var build = new Build(report, report.status() == Status.READY ? Optional.of(result) : Optional.empty());
            transferred = report.status() == Status.READY; return build;
        } finally { if (!transferred) result.close(); }
    }
    protected int createHandle(MemorySegment input, MemorySegment delegation, MemorySegment address, MemorySegment out) {
        return RgnNative.rgnIncrementalRegistryCreate(input, delegation, address, out);
    }
    protected int addHandle(MemorySegment handle, MemorySegment key, MemorySegment definition, MemorySegment out) {
        return RgnNative.rgnIncrementalRegistryAdd(handle, key, definition, out);
    }
    protected int inspectHandle(MemorySegment handle, MemorySegment out) { return RgnNative.rgnIncrementalRegistryInspect(handle, out); }
    protected int destroyHandle(MemorySegment handle) { return RgnNative.rgnIncrementalRegistryDestroy(handle); }
    protected MemorySegment definition(Registration value, SearchWire.Payload wire, Arena stubs) {
        return new IncrementalAlgorithmWire(value.algorithm(), value.capabilities(), slots, limits.maximumCallbackBytes(), this::diagnostic).definition(wire, stubs);
    }
    public SearchRegistry.Report add(String key, IncrementalAlgorithm.Capabilities capabilities, IncrementalAlgorithm algorithm) {
        return addOwned(key, new Registration(Objects.requireNonNull(capabilities), Objects.requireNonNull(algorithm)));
    }
    public IncrementalQuery.Build open(RevisableSearchGraph graph, IncrementalQuery.Open input) {
        Objects.requireNonNull(graph); Objects.requireNonNull(input);
        try (var selected = borrow(this)) { return NativeIncrementalQuery.open(graph, input, selected); }
    }
    public static Borrow borrow(IncrementalRegistry registry) { return borrow(registry, new Diagnostic()); }
    public static Borrow borrow(IncrementalRegistry registry, Diagnostic diagnostic) {
        if (!(registry instanceof NativeIncrementalRegistry root)) throw new IllegalArgumentException("An RGN-built incremental registry is required");
        return new Borrow(root, diagnostic);
    }
    public static final class Borrow implements AutoCloseable {
        private final NativeIncrementalRegistry root;
        private final Access access;
        private Borrow(NativeIncrementalRegistry root, Diagnostic diagnostic) { this.root = root; access = root.access(diagnostic); }
        public MemorySegment handle() { return access.handle(); }
        public NativeIncrementalRegistry root() { access.handle(); return root; }
        public Diagnostic diagnostic() { return access.diagnostic(); }
        public void close() { access.close(); }
    }
}

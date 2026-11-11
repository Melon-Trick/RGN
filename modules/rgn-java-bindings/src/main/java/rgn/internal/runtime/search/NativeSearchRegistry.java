// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.search;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.ffm.RgnNative;
import rgn.internal.transport.search.SearchAlgorithmWire;
import rgn.internal.transport.search.SearchCallbackState.Diagnostic;
import rgn.internal.transport.search.SearchWire;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.SearchSpace;
import rgn.support.Status;

/** Static-family adapter over the shared registry owner. */
public final class NativeSearchRegistry extends NativeRegistryOwner<SearchAlgorithm> implements SearchRegistry {
    private NativeSearchRegistry(Limits limits) { super(limits); }
    public static Build create(Limits limits) { return create(limits, null); }
    public static Build create(Limits limits, DelegationLimits delegation) {
        var result = new NativeSearchRegistry(limits);
        boolean transferred = false;
        try {
            var report = result.initialize(delegation);
            var build = new Build(report, report.status() == Status.READY ? Optional.of(result) : Optional.empty());
            transferred = report.status() == Status.READY;
            return build;
        } finally { if (!transferred) result.close(); }
    }
    protected int createHandle(MemorySegment input, MemorySegment delegation, MemorySegment address, MemorySegment out) {
        return delegation.address() == 0 ? RgnNative.rgnSearchRegistryCreate(input, address, out)
            : RgnNative.rgnSearchRegistryCreateWithDelegation(input, delegation, address, out);
    }
    protected int addHandle(MemorySegment handle, MemorySegment key, MemorySegment definition, MemorySegment out) {
        return RgnNative.rgnSearchRegistryAdd(handle, key, definition, out);
    }
    protected int inspectHandle(MemorySegment handle, MemorySegment out) { return RgnNative.rgnSearchRegistryInspect(handle, out); }
    protected int destroyHandle(MemorySegment handle) { return RgnNative.rgnSearchRegistryDestroy(handle); }
    protected MemorySegment definition(SearchAlgorithm algorithm, SearchWire.Payload wire, Arena stubs) {
        return new SearchAlgorithmWire(algorithm, slots, limits.maximumCallbackBytes(), this::diagnostic).definition(wire, stubs);
    }
    public Report add(String key, SearchAlgorithm algorithm) { return addOwned(key, algorithm); }
    public SearchQuery.Build open(SearchSpace source, SearchQuery.Request request) {
        Objects.requireNonNull(source); Objects.requireNonNull(request);
        try (var selected = borrow(this)) { return NativeSearchQuery.open(source, request, selected); }
    }
    public static Borrow borrow(SearchRegistry registry) { return borrow(registry, new Diagnostic()); }
    public static Borrow borrow(SearchRegistry registry, Diagnostic diagnostic) {
        if (!(registry instanceof NativeSearchRegistry root)) throw new IllegalArgumentException("An RGN-built search registry is required");
        return new Borrow(root, diagnostic);
    }
    /** Typed family view; lifecycle/guards live in the shared owner Access. */
    public static final class Borrow implements AutoCloseable {
        private final NativeSearchRegistry root;
        private final Access access;
        private Borrow(NativeSearchRegistry root, Diagnostic diagnostic) { this.root = root; access = root.access(diagnostic); }
        public MemorySegment handle() { return access.handle(); }
        public NativeSearchRegistry root() { access.handle(); return root; }
        public Diagnostic diagnostic() { return access.diagnostic(); }
        public void close() { access.close(); }
    }
}

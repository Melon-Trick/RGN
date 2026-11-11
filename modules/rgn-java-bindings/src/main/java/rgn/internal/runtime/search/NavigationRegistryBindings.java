// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.search;

import java.lang.WrongThreadException;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.SegmentAllocator;
import rgn.internal.ffm.RgnNavigationRegistries;
import rgn.internal.transport.search.SearchCallbackState.Diagnostic;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.IncrementalRegistry;

/** Shared references and one query diagnostic, never another native owner/table. */
public final class NavigationRegistryBindings {
    private final Thread owner = Thread.currentThread();
    private final SearchRegistry search;
    private final IncrementalRegistry repair;
    private final Diagnostic diagnostic = new Diagnostic();
    public NavigationRegistryBindings(SearchRegistry search, IncrementalRegistry repair) {
        this.search = search; this.repair = repair;
    }
    private void checkOwner() {
        if (Thread.currentThread() != owner) throw new WrongThreadException("Navigation registries belong to another thread");
    }
    public boolean isEmpty() { checkOwner(); return search == null && repair == null; }
    /** O(1) reference/diagnostic capture, no registry/geometry copy. VM controls excluded. */
    public NavigationRegistryBindings newQuery() { checkOwner(); return new NavigationRegistryBindings(search, repair); }
    /** O(1) diagnostic reference only. Failure suppliers must not capture this
     * whole bundle and keep both registry roots after plan retirement. Native
     * resources, VM controls and the Throwable graph remain separately owned. */
    public Diagnostic diagnostic() { checkOwner(); return diagnostic; }
    public Call borrow() {
        checkOwner();
        var selected = search == null ? null : NativeSearchRegistry.borrow(search, diagnostic);
        NativeIncrementalRegistry.Borrow selectedRepair = null;
        try {
            selectedRepair = repair == null ? null : NativeIncrementalRegistry.borrow(repair, diagnostic);
            return new Call(this, selected, selectedRepair);
        } catch (Throwable error) {
            if (selectedRepair != null) selectedRepair.close();
            if (selected != null) selected.close();
            throw error;
        }
    }
    public static final class Call implements AutoCloseable {
        private NavigationRegistryBindings bindings;
        private final NativeSearchRegistry.Borrow search;
        private final NativeIncrementalRegistry.Borrow repair;
        private Call(NavigationRegistryBindings bindings, NativeSearchRegistry.Borrow search, NativeIncrementalRegistry.Borrow repair) {
            this.bindings = bindings; this.search = search; this.repair = repair;
        }
        public NavigationRegistryBindings bindings() {
            if (bindings == null) throw new IllegalStateException("Registry call has ended");
            bindings.checkOwner(); return bindings;
        }
        public MemorySegment write(SegmentAllocator wire) {
            bindings();
            var result = RgnNavigationRegistries.allocate(wire);
            RgnNavigationRegistries.search(result, search == null ? MemorySegment.NULL : search.handle());
            RgnNavigationRegistries.repair(result, repair == null ? MemorySegment.NULL : repair.handle());
            return result;
        }
        public void close() {
            if (bindings == null) return;
            bindings.checkOwner();
            try { if (repair != null) repair.close(); }
            finally { if (search != null) search.close(); bindings = null; }
        }
    }
}

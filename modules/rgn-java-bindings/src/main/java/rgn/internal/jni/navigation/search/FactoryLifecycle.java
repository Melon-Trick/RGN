// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.search;

import java.lang.foreign.Arena;
import java.util.Objects;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.support.Status;

/** Confined VM state accounting; no pointer table or second native owner protocol. */
final class FactoryLifecycle {
    private final Thread owner = Thread.currentThread();
    private final int maximum;
    private int live;
    private long failures;
    private Throwable failure;
    private boolean capturingRetirement;
    private Throwable capturedRetirementFailure;

    FactoryLifecycle(int maximum) { this.maximum = maximum; }
    private void requireOwner() {
        if (Thread.currentThread() != owner)
            throw new WrongThreadException("Search factory belongs to another thread");
    }
    int live() {
        requireOwner();
        return live;
    }
    long failures() {
        requireOwner();
        return failures;
    }
    Throwable failure() {
        requireOwner();
        return failure;
    }
    private void failed(Throwable error) {
        if (capturingRetirement && capturedRetirementFailure == null)
            capturedRetirementFailure = error;
        if (failures != Long.MAX_VALUE)
            ++failures;
        if (failure == null)
            failure = error;
    }
    void beginRetirementCapture() {
        requireOwner();
        if (capturingRetirement)
            throw new IllegalStateException("Retirement capture already active");
        capturingRetirement = true;
        capturedRetirementFailure = null;
    }
    Throwable endRetirementCapture() {
        requireOwner();
        var error = capturedRetirementFailure;
        capturedRetirementFailure = null;
        capturingRetirement = false;
        return error;
    }
    Lease create(SearchAlgorithm factory, SearchAlgorithm.Input input, long token) {
        requireOwner();
        Lease lease = new Lease(this, input);
        try (var context = new FactoryContext.SearchView(lease, token)) {
            lease.state = Objects.requireNonNull(factory.create(input, context));
            lease.initial = Objects.requireNonNull(lease.state.report());
            return lease;
        } catch (Throwable error) {
            // Retire before propagating the ORIGINAL failure, including report()
            // after the factory returned. close() contains its separate diagnostic.
            lease.close();
            throw error;
        }
    }
    boolean retire(Storage<?> lease) {
        requireOwner();
        if (lease.owner != this)
            throw new IllegalArgumentException("Foreign search state");
        return lease.close();
    }
    Lease refused(SearchAlgorithm.Input input, SearchAlgorithm.Snapshot snapshot) {
        requireOwner();
        return new Lease(this, input, snapshot);
    }

    // One technical VM/storage lifecycle for each query family. The state type
    // remains specific to its family; no operation dispatch or pointer registry.
    abstract static class Storage<S extends AutoCloseable> {
        final FactoryLifecycle owner;
        final Arena memory;
        S state;
        private boolean closed;
        final void requireOwner() { owner.requireOwner(); }
        Storage(FactoryLifecycle owner, boolean refused) {
            owner.requireOwner();
            this.owner = owner;
            if (refused) {
                memory = null;
                closed = true;
                return;
            }
            if (owner.live >= owner.maximum)
                throw new SearchQuery.SearchException(Status.MEMORY_LIMIT);
            // Allocation may throw before a VM slot is acquired. Once acquired,
            // every fully constructed storage is retired through the same path.
            memory = Arena.ofConfined();
            ++owner.live;
        }
        final boolean close() {
            owner.requireOwner();
            if (closed)
                return true;
            // Set before user cleanup: failures and recursive attempts never retry
            // State.close. Workspace views stay alive until it returns/throws.
            closed = true;
            Throwable error = null;
            try {
                if (state != null)
                    state.close();
            } catch (Throwable problem) {
                error = problem;
            } finally {
                state = null;
                try {
                    memory.close();
                } catch (Throwable problem) {
                    if (error == null)
                        error = problem;
                }
                --owner.live;
            }
            if (error != null)
                owner.failed(error);
            return error == null;
        }
    }

    static final class Lease extends Storage<SearchAlgorithm.State> {
        final SearchAlgorithm.Input input;
        SearchAlgorithm.Snapshot initial;
        Lease(FactoryLifecycle owner, SearchAlgorithm.Input input) {
            super(owner, false);
            this.input = input;
        }
        private Lease(FactoryLifecycle owner, SearchAlgorithm.Input input,
                      SearchAlgorithm.Snapshot snapshot) {
            super(owner, true);
            this.input = input;
            initial = snapshot;
        }
    }
}

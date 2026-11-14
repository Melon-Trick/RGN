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
        if (failures != Long.MAX_VALUE)
            ++failures;
        if (failure == null)
            failure = error;
    }
    Lease create(SearchAlgorithm factory, SearchAlgorithm.Input input, long token) {
        requireOwner();
        if (live >= maximum)
            throw new SearchQuery.SearchException(Status.MEMORY_LIMIT);
        ++live;
        Lease lease;
        try {
            lease = new Lease(this, input);
        } catch (Throwable error) {
            --live;
            throw error;
        }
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
    boolean retire(Lease lease) {
        requireOwner();
        if (lease.owner != this)
            throw new IllegalArgumentException("Foreign search state");
        return lease.close();
    }
    Lease refused(SearchAlgorithm.Input input, SearchAlgorithm.Snapshot snapshot) {
        requireOwner();
        return new Lease(this, input, snapshot);
    }

    static final class Lease {
        final FactoryLifecycle owner;
        final Arena memory;
        final SearchAlgorithm.Input input;
        SearchAlgorithm.State state;
        SearchAlgorithm.Snapshot initial;
        private boolean closed;
        Lease(FactoryLifecycle owner, SearchAlgorithm.Input input) {
            this.owner = owner;
            this.input = input;
            memory = Arena.ofConfined();
        }
        private Lease(FactoryLifecycle owner, SearchAlgorithm.Input input,
                      SearchAlgorithm.Snapshot snapshot) {
            this.owner = owner;
            this.input = input;
            memory = null;
            initial = snapshot;
            closed = true;
        }
        boolean close() {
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
}

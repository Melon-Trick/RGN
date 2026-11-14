// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.search;

import java.util.Objects;
import rgn.navigation.search.IncrementalAlgorithm;

/** Typed incremental state; storage, quotas and retirement are shared with static queries. */
final class IncrementalLifecycle {
    private IncrementalLifecycle() {}
    static Lease create(FactoryLifecycle owner, IncrementalAlgorithm algorithm,
                        IncrementalAlgorithm.Input input, long token) {
        Lease lease = new Lease(owner, input, false);
        try (var context = new IncrementalContext(lease, token)) {
            lease.state = Objects.requireNonNull(algorithm.create(input, context));
            lease.initial = Objects.requireNonNull(lease.state.report());
            return lease;
        } catch (Throwable error) {
            lease.close();
            throw error;
        }
    }
    static Lease refused(FactoryLifecycle owner, IncrementalAlgorithm.Input input,
                         IncrementalAlgorithm.Snapshot snapshot) {
        Lease lease = new Lease(owner, input, true);
        lease.initial = snapshot;
        return lease;
    }
    static final class Lease extends FactoryLifecycle.Storage<IncrementalAlgorithm.State> {
        IncrementalAlgorithm.Input input;
        IncrementalAlgorithm.Snapshot initial;
        Lease(FactoryLifecycle owner, IncrementalAlgorithm.Input input, boolean refused) {
            super(owner, refused);
            this.input = input;
        }
    }
}

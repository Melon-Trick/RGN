// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.search;

import java.lang.WrongThreadException;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.function.Supplier;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.transport.GeometryWire;
import rgn.navigation.search.SearchSpace;
import rgn.support.Revision;

/** Common metadata/confinement/error protocol for static and revisable sources. */
abstract class SearchSourceCallbacks {
    private final Thread owner = Thread.currentThread();
    private final Supplier<Revision> revision;
    private final Supplier<SearchSpace.Availability> availability;
    private final MemorySegment epoch;
    private Throwable failure;
    SearchSourceCallbacks(Supplier<Revision> revision, Supplier<SearchSpace.Availability> availability,
                          Arena lifetime, SearchWire.Payload setup) {
        this.revision = revision; this.availability = availability;
        setup.charge(RgnRevision.sizeof());
        epoch = RgnRevision.allocate(lifetime);
    }
    public final Throwable failure() { return failure; }
    final void checkThread() {
        if (Thread.currentThread() != owner) throw new WrongThreadException("Search source belongs to another thread");
    }
    final void failed(Throwable error) { if (failure == null) failure = error; }
    final MemorySegment metadata() {
        try {
            checkThread();
            GeometryWire.write(epoch, Objects.requireNonNull(revision.get()));
        } catch (Throwable error) {
            failed(error);
            epoch.fill((byte)0);
        }
        return epoch;
    }
    final int exhaustion() {
        try {
            checkThread();
            return SearchWire.availability(Objects.requireNonNull(availability.get()));
        } catch (Throwable error) {
            failed(error);
            return RgnNative.rgnSearchSourceCallbackFailure();
        }
    }
}

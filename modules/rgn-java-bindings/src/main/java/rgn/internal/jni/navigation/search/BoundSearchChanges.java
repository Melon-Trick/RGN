// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.search;

import java.util.Objects;
import java.util.Optional;
import rgn.navigation.search.SearchChanges;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.support.Revision;
import rgn.support.Status;

/** Public batch contract over the same immutable JNI snapshot used by native sessions. */
public final class BoundSearchChanges implements SearchChanges {
    private final Thread owner = Thread.currentThread();
    private final NativeChanges peer;
    private final Report creation;
    private final long inspectBytes;
    private boolean closed;

    private BoundSearchChanges(NativeChanges peer, Report creation, long inspectBytes) {
        this.peer = peer;
        this.creation = creation;
        this.inspectBytes = inspectBytes;
    }

    private static Build refused(Status status, Phase phase, long count) {
        return new Build(new Report(status, phase, 0, count, 0, 0, 0, 0, 0, 0, 0),
                         Optional.empty());
    }

    public static Build create(Revision from, Revision to, long[] states, Limits limits) {
        Objects.requireNonNull(from);
        Objects.requireNonNull(to);
        Objects.requireNonNull(states);
        Objects.requireNonNull(limits);
        if (NativeRawQuery.ownerCallActive())
            return refused(Status.REENTRANT, Phase.NOT_STARTED, states.length);
        if (states.length > limits.maximumInputStates())
            return refused(Status.REFUSED, Phase.STATE_LIMIT, states.length);
        var controls = NativeChanges.controls();
        if (states.length > limits.maximumInputBytes() / controls.stateBytes() ||
            limits.maximumWireBytes() < controls.createWireBytes() ||
            limits.maximumWireBytes() < controls.inspectWireBytes() ||
            states.length >
                (limits.maximumWireBytes() - controls.createWireBytes()) / controls.stateBytes())
            return refused(Status.MEMORY_LIMIT, Phase.MEMORY_LIMIT, states.length);
        var input = new NativeChanges.Limits(
            limits.maximumInputStates(),
            Math.min(limits.maximumInputBytes(),
                     limits.maximumWireBytes() - controls.createWireBytes()),
            limits.maximumBytes(), limits.work(), controls.peerBytes());
        var built = NativeChanges.create(from, to, states, input);
        boolean transferred = false;
        try {
            var facts = built.report();
            var statistics = facts.statistics();
            var report = new Report(
                facts.status(), facts.nativeStatus().phase(), facts.work(), states.length,
                statistics.map(NativeChanges.Statistics::changedStates).orElse(0L),
                statistics.map(NativeChanges.Statistics::residentBytes).orElse(0L),
                statistics.map(NativeChanges.Statistics::peakBytes).orElse(0L),
                statistics.map(NativeChanges.Statistics::quotaControlBytes).orElse(0L),
                facts.conversionPeakBytes(), facts.handleBytes(), facts.wireBytes());
            var changes = built.changes().map(value
                                              -> (SearchChanges) new BoundSearchChanges(
                                                  value, report, controls.inspectWireBytes()));
            var result = new Build(report, changes);
            transferred = true;
            return result;
        } finally {
            if (!transferred)
                built.changes().ifPresent(NativeChanges::close);
        }
    }

    private void requireOwner() {
        if (Thread.currentThread() != owner)
            throw new WrongThreadException("Changes belong to another thread");
    }
    NativeChanges nativeValue() {
        requireOwner();
        if (closed)
            throw new IllegalStateException("Changes are closed");
        if (NativeRawQuery.ownerCallActive())
            throw new SearchException(Status.REENTRANT);
        return peer;
    }
    @Override
    public Report inspect() {
        var facts = nativeValue().inspect().statistics();
        return new Report(Status.READY, Phase.READY, creation.work(), creation.inputStates(),
                          facts.changedStates(), facts.residentBytes(), facts.peakBytes(),
                          facts.quotaControlBytes(), creation.inputBytes(),
                          creation.transportControlBytes(), inspectBytes);
    }
    @Override
    public void close() {
        requireOwner();
        if (closed)
            return;
        nativeValue().close();
        closed = true;
    }
}

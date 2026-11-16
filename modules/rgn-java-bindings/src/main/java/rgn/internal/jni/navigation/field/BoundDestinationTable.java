// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.field;

import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.internal.jni.support.NativeOwner;
import rgn.navigation.field.DestinationTable;
import rgn.navigation.search.RevisableSearchGraph;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.navigation.search.SearchSpace.Context;
import rgn.support.Revision;
import rgn.support.Status;

/** A confined alias of a shared immutable native reverse-search table. */
public final class BoundDestinationTable extends NativeOwner implements DestinationTable {
    private record
        Layout(long revision, long graph, long input, long pointer, long report, long lookup) {}
    private static final Layout LAYOUT = layout();

    private BoundDestinationTable(long handle) { super(handle); }

    public static Build build(RevisableSearchGraph graph, Input input) {
        var wire = new Budget(input.maximumWireBytes());
        if (!wire.visit(LAYOUT.revision()) || !wire.visit(LAYOUT.graph())
            || !wire.visit(LAYOUT.input()) || !wire.visit(LAYOUT.pointer())
            || !wire.visit(LAYOUT.report()))
            return refused(Status.MEMORY_LIMIT, wire.used);
        if (NativeRawQuery.ownerCallActive())
            return refused(Status.REENTRANT, wire.used);
        return buildValue(new GraphSource(graph), input, wire.used);
    }

    private static Build refused(Status status, long wire) {
        return new Build(status, Optional.empty(), Optional.empty(), wire, Optional.empty());
    }

    @Override
    public Inspection statistics(long maximumWireBytes) {
        if (maximumWireBytes < 0)
            throw new IllegalArgumentException("Negative table inspection quota");
        long address = enter();
        try {
            long bytes = LAYOUT.report();
            if (bytes > maximumWireBytes)
                return new Inspection(Status.MEMORY_LIMIT, Optional.empty(), 0);
            if (NativeRawQuery.ownerCallActive())
                return new Inspection(Status.REENTRANT, Optional.empty(), bytes);
            return new Inspection(Status.READY, Optional.of(statisticsValue(address)), bytes);
        } finally {
            leave();
        }
    }

    @Override
    public DestinationTable share() {
        long address = enter();
        try {
            return shareValue(address);
        } finally {
            leave();
        }
    }

    @Override
    public Lookup lookup(long state, Revision expectedGraph, ReadLimits limits) {
        long address = enter();
        try {
            var wire = new Budget(limits.maximumWireBytes());
            if (!wire.visit(LAYOUT.revision()))
                return new Lookup(Status.MEMORY_LIMIT, Optional.empty(), 0, wire.used);
            Objects.requireNonNull(expectedGraph);
            if (!wire.visit(LAYOUT.lookup()))
                return new Lookup(Status.MEMORY_LIMIT, Optional.empty(), 0, wire.used);
            if (NativeRawQuery.ownerCallActive())
                return new Lookup(Status.REENTRANT, Optional.empty(), 0, wire.used);
            return lookupValue(address, state, expectedGraph, limits.work(), wire.used);
        } finally {
            leave();
        }
    }

    @Override
    protected void destroy(long handle) {
        closeValue(handle);
    }

    private static final class Budget {
        private final long maximum;
        private long used;

        Budget(long maximum) { this.maximum = maximum; }

        boolean visit(long bytes) {
            if (bytes > maximum - used)
                return false;
            used += bytes;
            return true;
        }
    }

    /** A refused host grant is data. Other thrown objects become the build cause. */
    private record GraphSource(RevisableSearchGraph source) implements RevisableSearchGraph {
        @Override
        public Revision revision() {
            return source.revision();
        }
        @Override
        public Availability exhaustion() {
            return source.exhaustion();
        }
        @Override
        public Presence presence(long state, Context context) {
            try {
                return source.presence(state, context);
            } catch (SearchException refusal) {
                return new Presence(availability(refusal.status()), false);
            }
        }
        @Override
        public Bound estimate(long from, long to, Context context) {
            try {
                return source.estimate(from, to, context);
            } catch (SearchException refusal) {
                return new Bound(availability(refusal.status()), 0);
            }
        }
        @Override
        public Availability arcs(long state, Adjacency adjacency, Sink sink, Context context) {
            try {
                return source.arcs(state, adjacency, sink, context);
            } catch (SearchException refusal) {
                return availability(refusal.status());
            }
        }
        private static Availability availability(Status status) {
            return switch (status) {
                case MISSING_DATA -> Availability.MISSING_DATA;
                case UNSUPPORTED -> Availability.UNSUPPORTED;
                case WORK_LIMIT -> Availability.WORK_LIMIT;
                case MEMORY_LIMIT -> Availability.MEMORY_LIMIT;
                case STALE -> Availability.STALE;
                case ALLOCATION_FAILURE -> Availability.ALLOCATION_FAILURE;
                case CALLBACK_FAILURE -> Availability.CALLBACK_FAILURE;
                case NUMERIC_RANGE -> Availability.NUMERIC_RANGE;
                default -> Availability.INVALID;
            };
        }
    }

    private static native Layout layout();
    private static native Build buildValue(RevisableSearchGraph graph, Input input, long wireBytes);
    private static native Statistics statisticsValue(long handle);
    private static native BoundDestinationTable shareValue(long handle);
    private static native Lookup lookupValue(long handle, long state, Revision revision, long work,
                                             long wireBytes);
    private static native void closeValue(long handle);
}

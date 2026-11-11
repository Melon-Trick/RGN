// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.field;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Optional;
import java.util.function.BiFunction;
import java.util.function.Function;
import rgn.internal.ffm.RgnDestinationLookupReport;
import rgn.internal.ffm.RgnDestinationTableInput;
import rgn.internal.ffm.RgnDestinationTableReport;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.internal.transport.search.IncrementalGraphWire;
import rgn.internal.transport.search.SearchWire;
import rgn.internal.transport.steering.SteeringWire;
import rgn.navigation.field.DestinationTable;
import rgn.navigation.search.RevisableSearchGraph;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.support.Revision;
import rgn.support.Status;
import static java.lang.foreign.ValueLayout.ADDRESS;

/** One native table lifetime protocol, also used by physical field specializations. */
public class NativeDestinationTable implements DestinationTable {
    protected static final class Lifetime {
        final Thread thread = Thread.currentThread();
        final Arena arena = Arena.ofConfined();
        final HostCallbacks callbacks = new HostCallbacks();
        int references = 1;
        boolean busy;
    }

    protected final Lifetime lifetime;
    protected MemorySegment handle;
    protected NativeDestinationTable(MemorySegment handle, Lifetime lifetime) {
        this.handle = handle;
        this.lifetime = lifetime;
    }
    protected NativeDestinationTable alias(MemorySegment handle) {
        return new NativeDestinationTable(handle, lifetime);
    }
    public static Build build(RevisableSearchGraph graph, Input input) {
        MemorySegment handle = MemorySegment.NULL;
        boolean transferred = false;
        // All graph stubs are temporary. Native publication retains only its table;
        // unlike incremental sessions it needs no graph callback after this call.
        try (var callbacks = Arena.ofConfined(); var call = Arena.ofConfined()) {
            var wire = new SearchWire.Payload(call, input.maximumWireBytes());
            IncrementalGraphWire source = null;
            try {
                source =
                    new IncrementalGraphWire(graph, callbacks, wire, input.maximumCallbackBytes());
                var request = RgnDestinationTableInput.allocate(wire);
                RgnDestinationTableInput.graph(request).copyFrom(source.graph());
                RgnDestinationTableInput.destination(request, input.destination());
                SearchWire.limits(RgnDestinationTableInput.limits(request), input.limits());
                RgnDestinationTableInput.work(request, input.work());
                var address = wire.allocate(ADDRESS);
                var output = RgnDestinationTableReport.allocate(wire);
                var status = NativeStatus.decode(
                    RgnNative.rgnDestinationTableBuild(request, address, output));
                handle = address.get(ADDRESS, 0);
                if ((status == Status.READY) == handle.equals(MemorySegment.NULL))
                    throw new LinkageError("Inconsistent native table handle/status " + status);
                var statistics = status == Status.REENTRANT ? Optional.<Statistics>empty()
                                                            : Optional.of(readStatistics(output));
                if (status != Status.READY)
                    return new Build(status, Optional.empty(), statistics, wire.used(),
                                     Optional.ofNullable(source.failure()));
                var owner = new Lifetime();
                try {
                    var table = new NativeDestinationTable(handle, owner);
                    var result = new Build(status, Optional.of(table), statistics, wire.used(),
                                           Optional.ofNullable(source.failure()));
                    transferred = true;
                    return result;
                } finally {
                    if (!transferred)
                        owner.arena.close();
                }
            } catch (SearchException refused) {
                return new Build(refused.status(), Optional.empty(), Optional.empty(), wire.used(),
                                 Optional.ofNullable(source == null ? null : source.failure()));
            } finally {
                if (!transferred && !handle.equals(MemorySegment.NULL))
                    RgnNative.rgnDestinationFieldDestroy(handle);
            }
        }
    }
    private static Statistics readStatistics(MemorySegment output) {
        return new Statistics(GeometryWire.revision(RgnDestinationTableReport.graph(output)),
                              RgnDestinationTableReport.destination(output),
                              RgnDestinationTableReport.work(output),
                              RgnDestinationTableReport.states(output),
                              SearchWire.statistics(RgnDestinationTableReport.traversal(output)),
                              new Memory(RgnDestinationTableReport.residentBytes(output),
                                         RgnDestinationTableReport.peakBytes(output),
                                         RgnDestinationTableReport.quotaControlBytes(output)),
                              RgnDestinationTableReport.ownerBytes(output),
                              SearchWire.phase(RgnDestinationTableReport.problem(output)));
    }
    @Override
    public Inspection statistics(long maximumWireBytes) {
        if (maximumWireBytes < 0)
            throw new IllegalArgumentException("Negative table inspection quota");
        enter();
        try (var arena = Arena.ofConfined()) {
            var wire = new SearchWire.Payload(arena, maximumWireBytes);
            try {
                var output = RgnDestinationTableReport.allocate(wire);
                var status =
                    NativeStatus.decode(RgnNative.rgnDestinationTableInspect(handle, output));
                return new Inspection(status,
                                      status == Status.READY ? Optional.of(readStatistics(output))
                                                             : Optional.empty(),
                                      wire.used());
            } catch (SearchException refused) {
                return new Inspection(refused.status(), Optional.empty(), wire.used());
            }
        } finally {
            lifetime.busy = false;
        }
    }
    /** Share the existing table/source and callback lifetime in O(1) work and fixed handle storage. */
    public DestinationTable share() {
        enter();
        var shared = MemorySegment.NULL;
        boolean transferred = false;
        try (var call = Arena.ofConfined()) {
            if (lifetime.references == Integer.MAX_VALUE) {
                throw new IllegalStateException("Field handle count is exhausted");
            }
            var output = call.allocate(ADDRESS);
            var status = NativeStatus.decode(RgnNative.rgnDestinationFieldShare(handle, output));
            shared = output.get(ADDRESS, 0);
            if (status != Status.READY) {
                throw new IllegalStateException("Field share failed: " + status);
            }
            if (shared.equals(MemorySegment.NULL)) {
                throw new LinkageError("RGN returned no shared field handle");
            }
            var result = alias(shared);
            ++lifetime.references;
            transferred = true;
            return result;
        } finally {
            if (!transferred && !shared.equals(MemorySegment.NULL)) {
                RgnNative.rgnDestinationFieldDestroy(shared);
            }
            lifetime.busy = false;
        }
    }

    public Lookup lookup(long state, Revision expectedGraph, ReadLimits limits) {
        return read(limits, wire -> {
            var expected = RgnRevision.allocate(wire);
            GeometryWire.write(expected, expectedGraph);
            var output = RgnDestinationLookupReport.allocate(wire);
            var status = NativeStatus.decode(RgnNative.rgnDestinationFieldLookup(
                handle, state, expected, limits.work(), output));
            var step = RgnDestinationLookupReport.hasStep(output) == 0
                           ? Optional.<Step>empty()
                           : Optional.of(new Step(RgnDestinationLookupReport.target(output),
                                                  RgnDestinationLookupReport.action(output)));
            return new Lookup(status, step, RgnDestinationLookupReport.work(output), wire.used());
        }, (failure, bytes) -> new Lookup(failure.status, Optional.empty(), 0, bytes));
    }

    protected final <T> T read(ReadLimits limits, Function<SteeringWire, T> operation,
                               BiFunction<SteeringWire.Failure, Long, T> refused) {
        enter();
        try (var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, limits.maximumWireBytes(), 0);
            try {
                // The reader encodes a fixed number of records in O(1) work and
                // temporary wire bytes. Native lookup/source/scratch costs are
                // separate and use this reader's explicit quotas.
                return operation.apply(wire);
            } catch (SteeringWire.Failure failure) {
                return refused.apply(failure, wire.used());
            }
        } finally {
            lifetime.busy = false;
        }
    }

    protected final void requireOwner() {
        if (Thread.currentThread() != lifetime.thread) {
            throw new WrongThreadException("The destination field belongs to another thread");
        }
    }

    protected final void requireOpen() {
        requireOwner();
        if (handle.equals(MemorySegment.NULL) || lifetime.busy) {
            throw new IllegalStateException("The destination field is closed or inside a callback");
        }
    }

    protected final void enter() {
        requireOpen();
        lifetime.callbacks.takeFailure();
        lifetime.busy = true;
    }

    @Override
    public void close() {
        requireOwner();
        if (handle.equals(MemorySegment.NULL)) {
            return;
        }
        enter();
        try {
            var status = NativeStatus.decode(RgnNative.rgnDestinationFieldDestroy(handle));
            if (status != Status.READY) {
                throw new IllegalStateException("Field close failed: " + status);
            }
            handle = MemorySegment.NULL;
            if (--lifetime.references == 0) {
                lifetime.arena.close();
            }
        } finally {
            lifetime.busy = false;
        }
    }
}

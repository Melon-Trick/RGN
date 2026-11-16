// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnGraphPresence;
import rgn.internal.ffm.RgnGraphArcs;
import rgn.internal.ffm.RgnGraphEstimate;
import rgn.internal.ffm.RgnRevisableGraph;
import rgn.internal.ffm.RgnSearchRevision;
import rgn.internal.ffm.RgnSearchExhaustion;
import rgn.internal.ffm.RgnSearchPresence;
import rgn.internal.ffm.RgnSearchBound;
import rgn.internal.ffm.RgnSearchArc;
import rgn.internal.ffm.RgnSearchArcConsumer;
import rgn.internal.ffm.RgnSearchKey;
import rgn.internal.ffm.RgnSearchReport;
import rgn.internal.ffm.RgnSearchPathStep;
import rgn.internal.ffm.RgnSearchRegistryInput;
import rgn.internal.ffm.RgnSearchRegistryReport;
import rgn.internal.ffm.RgnSearchDelegationLimits;
import rgn.internal.ffm.RgnSearchCopyAlgorithm;
import rgn.internal.ffm.RgnSearchCancelAlgorithm;
import rgn.internal.ffm.RgnSearchChangesInput;
import rgn.internal.ffm.RgnSearchChangesReport;
import rgn.internal.ffm.RgnIncrementalLimits;
import rgn.internal.ffm.RgnIncrementalRequest;
import rgn.internal.ffm.RgnIncrementalOpenInput;
import rgn.internal.ffm.RgnIncrementalReport;
import rgn.internal.ffm.RgnIncrementalUpdateReport;
import rgn.internal.ffm.RgnIncrementalFactoryInput;
import rgn.internal.ffm.RgnIncrementalMutationInput;
import rgn.internal.ffm.RgnIncrementalAlgorithmSnapshot;
import rgn.internal.ffm.RgnIncrementalAlgorithmUpdate;
import rgn.internal.ffm.RgnIncrementalAlgorithmDefinition;
import rgn.internal.ffm.RgnIncrementalCreateAlgorithm;
import rgn.internal.ffm.RgnIncrementalAdvanceAlgorithm;
import rgn.internal.ffm.RgnIncrementalMutateAlgorithm;
import rgn.internal.ffm.RgnNavigationRegistries;
import rgn.internal.ffm.RgnNavigationRepairLayers;
import rgn.internal.ffm.RgnNavigationRepairOverride;
import rgn.internal.ffm.RgnNavigationRepairProvenance;
import rgn.internal.ffm.RgnNavigationContextReport;
import rgn.internal.ffm.RgnNavigationCompositionReport;
import rgn.internal.ffm.RgnNavigationSectionReport;
import rgn.internal.transport.FfmLibrary;

/** Generated protocol only; no public facade or custom physical journey claimed here. */
public final class IncrementalFfmContract {
    private IncrementalFfmContract() {}
    private static void require(boolean value, String reason) {
        if (!value) throw new AssertionError(reason);
    }
    @FunctionalInterface private interface Call { int run() throws Throwable; }
    private static class Callbacks {
        Throwable failure;
        int contain(Call call) {
            try { return call.run(); }
            catch (Throwable error) {
                if (failure == null) failure = error;
                return RgnNative.rgnCallbackFailure();
            }
        }
    }
    private static void revision(MemorySegment output, long identity, long version) {
        RgnRevision.identity(output, identity);
        RgnRevision.revision(output, version);
    }
    private static MemorySegment key(Arena arena, String value) {
        var output = RgnSearchKey.allocate(arena);
        var bytes = arena.allocateFrom(value);
        RgnSearchKey.data(output, bytes);
        RgnSearchKey.bytes(output, bytes.byteSize() - 1);
        return output;
    }
    private static MemorySegment request(Arena arena, long initial, long version) {
        var output = RgnIncrementalRequest.allocate(arena);
        RgnIncrementalRequest.initial(output, initial);
        RgnIncrementalRequest.terminal(output, 3);
        revision(RgnIncrementalRequest.revision(output), 501, version);
        return output;
    }
    private enum Fault { NONE, THROW, WORK, SCRATCH, MISSING, MALFORMED }
    private static final class Graph extends Callbacks implements AutoCloseable {
        final Arena arena = Arena.ofConfined();
        final MemorySegment wire = RgnRevisableGraph.allocate(arena);
        final MemorySegment epoch = RgnRevision.allocate(arena);
        final boolean blocked;
        long token;
        Fault fault = Fault.NONE;
        Graph(long version, boolean blocked) {
            this.blocked = blocked;
            revision(epoch, 71, version);
            RgnRevisableGraph.revision(wire, RgnSearchRevision.allocate(user -> epoch, arena));
            RgnRevisableGraph.exhaustion(wire, RgnSearchExhaustion.allocate(
                user -> RgnNative.rgnSearchSourceReady(), arena));
            RgnRevisableGraph.presence(wire, RgnGraphPresence.allocate((user, context, state, output) ->
                contain(() -> {
                    token = context;
                    require(RgnNative.rgnIncrementalDestroy(MemorySegment.NULL) == RgnNative.rgnReentrant(),
                        "source remains guarded against reentry");
                    if (fault == Fault.THROW) throw new IllegalStateException("presence");
                    if (fault == Fault.WORK) RgnNative.rgnSearchConsume(context, Long.MAX_VALUE);
                    if (fault == Fault.SCRATCH) {
                        try (var local = Arena.ofConfined()) {
                            RgnNative.rgnSearchScratchAllocate(context, Long.MAX_VALUE, 8,
                                local.allocate(ValueLayout.ADDRESS));
                        }
                    }
                    if (RgnNative.rgnSearchConsume(context, 1) != RgnNative.rgnReady())
                        return RgnNative.rgnWorkLimit();
                    var out = output.reinterpret(RgnSearchPresence.sizeof());
                    RgnSearchPresence.status(out, fault == Fault.MISSING
                        ? RgnNative.rgnSearchSourceMissingData() : RgnNative.rgnSearchSourceReady());
                    RgnSearchPresence.present(out, fault == Fault.MALFORMED ? 2 : state >= 0 && state < 4 ? 1 : 0);
                    return RgnNative.rgnReady();
                }), arena));
            RgnRevisableGraph.estimate(wire, RgnGraphEstimate.allocate((user, context, from, to, output) ->
                contain(() -> {
                    token = context;
                    if (RgnNative.rgnSearchConsume(context, 1) != RgnNative.rgnReady())
                        return RgnNative.rgnWorkLimit();
                    var out = output.reinterpret(RgnSearchBound.sizeof());
                    RgnSearchBound.status(out, RgnNative.rgnSearchSourceReady());
                    RgnSearchBound.value(out, 0);
                    return RgnNative.rgnReady();
                }), arena));
            RgnRevisableGraph.arcs(wire, RgnGraphArcs.allocate((user, context, state, adjacency, output) ->
                contain(() -> {
                    token = context;
                    try (var local = Arena.ofConfined()) {
                        var edge = RgnSearchArc.allocate(local);
                        long[][] edges = {{0, 1, 10}, {1, 3, 13}, {0, 2, -17}, {2, 3, 23}};
                        double[] costs = {0, 1, 1, 3};
                        for (int i = 0; i < edges.length; ++i) {
                            if (blocked && i == 0) continue;
                            var row = edges[i];
                            if ((adjacency == RgnNative.rgnSearchOutgoing() ? row[0] : row[1]) != state)
                                continue;
                            RgnSearchArc.from(edge, row[0]); RgnSearchArc.target(edge, row[1]);
                            RgnSearchArc.action(edge, row[2]); RgnSearchArc.cost(edge, costs[i]);
                            RgnSearchArc.priority(edge, 4);
                            // Keep original directed orientation for INCOMING as well.
                            if (RgnNative.rgnSearchArcEmit(context, edge) != RgnNative.rgnReady()) break;
                        }
                        output.reinterpret(4).set(ValueLayout.JAVA_INT, 0, RgnNative.rgnSearchSourceReady());
                        return RgnNative.rgnReady();
                    }
                }), arena));
        }
        @Override public void close() { arena.close(); }
    }
    private static final class Changes implements AutoCloseable {
        final Arena arena = Arena.ofConfined();
        final MemorySegment report = RgnSearchChangesReport.allocate(arena);
        final MemorySegment handle;
        final int status;
        Changes(long from, long to, long... states) {
            var input = RgnSearchChangesInput.allocate(arena);
            revision(RgnSearchChangesInput.from(input), 71, from);
            revision(RgnSearchChangesInput.to(input), 71, to);
            var ids = arena.allocate(Math.max(1, states.length) * 8L, 8);
            for (int i = 0; i < states.length; ++i) ids.setAtIndex(ValueLayout.JAVA_LONG, i, states[i]);
            RgnSearchChangesInput.states(input, ids);
            RgnSearchChangesInput.count(input, states.length);
            RgnSearchChangesInput.maximumInputStates(input, 64);
            RgnSearchChangesInput.maximumInputBytes(input, 512);
            RgnSearchChangesInput.maximumBytes(input, 65536);
            RgnSearchChangesInput.work(input, 100000);
            var address = arena.allocate(ValueLayout.ADDRESS);
            status = RgnNative.rgnSearchChangesCreate(input, address, report);
            handle = address.get(ValueLayout.ADDRESS, 0);
        }
        @Override public void close() {
            if (handle.address() != 0)
                require(RgnNative.rgnSearchChangesDestroy(handle) == RgnNative.rgnReady(), "batch retired");
            arena.close();
        }
    }
    private static final class Query implements AutoCloseable {
        final Arena arena = Arena.ofConfined();
        final MemorySegment report = RgnIncrementalReport.allocate(arena);
        final MemorySegment handle;
        final int opened;
        long initial;
        Graph graph;
        Query(Graph graph, String strategy, Factory registry) {
            this(graph, strategy, registry, 100000, 64, 256, 1 << 20, 65536);
        }
        Query(Graph graph, String strategy, Factory registry, long work, long states,
              long queued, long memory, long output) {
            this.graph = graph;
            var input = RgnIncrementalOpenInput.allocate(arena);
            RgnIncrementalOpenInput.strategy(input, key(arena, strategy));
            RgnIncrementalOpenInput.graph(input, graph.wire);
            RgnIncrementalOpenInput.request(input, request(arena, 0, 1));
            var limits = RgnIncrementalOpenInput.limits(input);
            RgnIncrementalLimits.maximumStates(limits, states);
            RgnIncrementalLimits.maximumQueuedEntries(limits, queued);
            RgnIncrementalLimits.maximumRetainedBytes(limits, memory);
            RgnIncrementalLimits.maximumScratchBytes(limits, 65536);
            RgnIncrementalLimits.maximumChangedStates(limits, 64);
            RgnIncrementalOpenInput.work(input, work);
            RgnIncrementalOpenInput.maximumKeyBytes(input, 128);
            RgnIncrementalOpenInput.maximumOutputBytes(input, output);
            var address = arena.allocate(ValueLayout.ADDRESS);
            opened = registry == null ? RgnNative.rgnIncrementalOpen(input, address, report)
                : RgnNative.rgnIncrementalOpenWithRegistry(registry.handle, input, address, report);
            handle = address.get(ValueLayout.ADDRESS, 0);
        }
        int phase() { return RgnSearchReport.status(RgnIncrementalReport.search(report)); }
        long work() { return RgnIncrementalReport.grantWork(report); }
        double cost() { return RgnSearchReport.cost(RgnIncrementalReport.search(report)); }
        int run() {
            require(opened == RgnNative.rgnReady() && handle.address() != 0, "query published");
            for (int n = 0; n < 128 && phase() == RgnNative.rgnSearchInProgress(); ++n)
                RgnNative.rgnIncrementalAdvance(handle, 1, report);
            require(phase() != RgnNative.rgnSearchInProgress(), "bounded fixture finishes");
            return phase();
        }
        MemorySegment update(Graph next, Changes changes, long version, long work) {
            var result = RgnIncrementalUpdateReport.allocate(arena);
            require(RgnNative.rgnIncrementalUpdate(handle, next.wire, changes.handle,
                request(arena, initial, version), work, result) == RgnNative.rgnReady(), "update operation decoded");
            MemorySegment.copy(RgnIncrementalUpdateReport.current(result), 0, report, 0, RgnIncrementalReport.sizeof());
            if (RgnIncrementalUpdateReport.status(result) == RgnNative.rgnIncrementalAccepted()) graph = next;
            return result;
        }
        MemorySegment reanchor(long state, long version) {
            var result = RgnIncrementalUpdateReport.allocate(arena);
            int code = RgnNative.rgnIncrementalReanchor(handle, request(arena, state, version), 100000, result);
            require(code == (RgnIncrementalUpdateReport.status(result) == RgnNative.rgnIncrementalRequiresRestart()
                ? RgnNative.rgnUnsupported() : RgnNative.rgnReady()), "reanchor disposition matches transport status");
            if (RgnIncrementalUpdateReport.status(result) == RgnNative.rgnIncrementalAccepted()) initial = state;
            MemorySegment.copy(RgnIncrementalUpdateReport.current(result), 0, report, 0, RgnIncrementalReport.sizeof());
            return result;
        }
        void refresh(long version) {
            var result = RgnIncrementalUpdateReport.allocate(arena);
            require(RgnNative.rgnIncrementalRefresh(handle, request(arena, initial, version), 100000, result)
                == RgnNative.rgnReady() && RgnIncrementalUpdateReport.status(result) == RgnNative.rgnIncrementalAccepted(),
                "real refresh accepted");
            MemorySegment.copy(RgnIncrementalUpdateReport.current(result), 0, report, 0, RgnIncrementalReport.sizeof());
        }
        int copy(MemorySegment output, long capacity, MemorySegment count) {
            return RgnNative.rgnIncrementalCopyPath(handle, output, capacity, count, report);
        }
        @Override public void close() {
            if (handle.address() != 0)
                require(RgnNative.rgnIncrementalDestroy(handle) == RgnNative.rgnReady(), "query retired before sources");
            arena.close();
        }
    }
    private static void snapshot(MemorySegment output, MemorySegment report) {
        RgnIncrementalAlgorithmSnapshot.search(output, RgnIncrementalReport.search(report));
        RgnIncrementalAlgorithmSnapshot.ownSteps(output, 0);
        RgnIncrementalAlgorithmSnapshot.ownExpansions(output, 0);
        RgnIncrementalAlgorithmSnapshot.ownPendingChangedStates(output, 0);
    }
    private static final class Factory extends Callbacks implements AutoCloseable {
        final Arena arena = Arena.ofConfined();
        final MemorySegment handle;
        final MemorySegment report = RgnSearchRegistryReport.allocate(arena);
        final String backend;
        long token, consumerToken;
        int created, advanced, mutated, copied, cancelled, destroyed;
        boolean throwCreate, rejectAfterMutation, failDestroy;
        int badCopy;
        Factory(String backend) { this(backend, 8); }
        Factory(String backend, long children) {
            this.backend = backend;
            var input = RgnSearchRegistryInput.allocate(arena);
            RgnSearchRegistryInput.maximumStrategies(input, 1);
            RgnSearchRegistryInput.maximumKeyBytes(input, 128);
            RgnSearchRegistryInput.work(input, 100000);
            var limits = RgnSearchDelegationLimits.allocate(arena);
            RgnSearchDelegationLimits.maximumQueries(limits, children);
            RgnSearchDelegationLimits.maximumDepth(limits, 2);
            RgnSearchDelegationLimits.maximumKeyBytes(limits, 128);
            var address = arena.allocate(ValueLayout.ADDRESS);
            require(RgnNative.rgnIncrementalRegistryCreate(input, limits, address, report) == RgnNative.rgnReady(),
                "generated registry create");
            handle = address.get(ValueLayout.ADDRESS, 0);
            var definition = RgnIncrementalAlgorithmDefinition.allocate(arena);
            RgnIncrementalAlgorithmDefinition.capabilities(definition,
                RgnNative.rgnIncrementalMovingStart() | RgnNative.rgnIncrementalCanRefresh());
            RgnIncrementalAlgorithmDefinition.create(definition, RgnIncrementalCreateAlgorithm.allocate(
                (user, context, pointer, state, output) -> contain(() -> {
                    token = context;
                    try (var local = Arena.ofConfined()) {
                        var slot = local.allocate(ValueLayout.ADDRESS);
                        int code = RgnNative.rgnSearchWorkspaceAllocate(context, 8, 8, slot);
                        if (code != RgnNative.rgnReady()) return code;
                        var storage = slot.get(ValueLayout.ADDRESS, 0);
                        state.reinterpret(ValueLayout.ADDRESS.byteSize()).set(ValueLayout.ADDRESS, 0, storage);
                        ++created;
                        if (throwCreate) throw new IllegalStateException("partial create");
                        var source = pointer.reinterpret(RgnIncrementalFactoryInput.sizeof());
                        var presence = RgnSearchPresence.allocate(local);
                        require(RgnNative.rgnIncrementalGraphPresence(context,
                            RgnIncrementalRequest.initial(RgnIncrementalFactoryInput.request(source)), presence)
                            == RgnNative.rgnReady() && RgnSearchPresence.present(presence) == 1, "borrowed graph presence");
                        var bound = RgnSearchBound.allocate(local);
                        require(RgnNative.rgnIncrementalGraphEstimate(context, 0, 3, bound) == RgnNative.rgnReady()
                            && RgnSearchBound.value(bound) == 0, "borrowed graph estimate");
                        var status = local.allocate(ValueLayout.JAVA_INT);
                        int[] offered = {0};
                        var sink = RgnSearchArcConsumer.allocate((unused, borrow, edge) -> contain(() -> {
                            consumerToken = borrow;
                            require(RgnNative.rgnSearchConsume(borrow, 0) == RgnNative.rgnReady(), "consumer work borrow");
                            var arc = edge.reinterpret(RgnSearchArc.sizeof());
                            require(RgnSearchArc.from(arc) == 0, "original directed orientation");
                            ++offered[0];
                            return RgnNative.rgnReady();
                        }), local);
                        require(RgnNative.rgnIncrementalGraphArcs(context, 0, RgnNative.rgnSearchOutgoing(), sink,
                            MemorySegment.NULL, status) == RgnNative.rgnReady() && offered[0] > 0, "borrowed graph arcs");
                        var child = local.allocate(ValueLayout.JAVA_LONG);
                        var childReport = RgnIncrementalReport.allocate(local);
                        code = RgnNative.rgnIncrementalDelegateCreate(context, key(local, backend),
                            RgnIncrementalFactoryInput.limits(source), child, childReport);
                        storage.reinterpret(8).set(ValueLayout.JAVA_LONG, 0, child.get(ValueLayout.JAVA_LONG, 0));
                        snapshot(output.reinterpret(RgnIncrementalAlgorithmSnapshot.sizeof()), childReport);
                        return code;
                    }
                }), arena));
            RgnIncrementalAlgorithmDefinition.advance(definition, RgnIncrementalAdvanceAlgorithm.allocate(
                (state, context, steps, output) -> contain(() -> {
                    token = context; ++advanced;
                    try (var local = Arena.ofConfined()) {
                        var remaining = local.allocate(ValueLayout.JAVA_LONG);
                        require(RgnNative.rgnIncrementalRemainingSteps(context, remaining) == RgnNative.rgnReady()
                            && remaining.get(ValueLayout.JAVA_LONG, 0) == steps, "shared slice view");
                        var childReport = RgnIncrementalReport.allocate(local);
                        int code = RgnNative.rgnIncrementalDelegateAdvance(context, child(state), steps, childReport);
                        snapshot(output.reinterpret(RgnIncrementalAlgorithmSnapshot.sizeof()), childReport);
                        return code;
                    }
                }), arena));
            RgnIncrementalAlgorithmDefinition.mutate(definition, RgnIncrementalMutateAlgorithm.allocate(
                (state, context, pointer, output) -> contain(() -> {
                    token = context; ++mutated;
                    try (var local = Arena.ofConfined()) {
                        var inputView = pointer.reinterpret(RgnIncrementalMutationInput.sizeof());
                        var id = local.allocate(ValueLayout.JAVA_LONG);
                        for (long i = 0; i < RgnIncrementalMutationInput.changedStates(inputView); ++i)
                            require(RgnNative.rgnIncrementalChangedState(context, i, id) == RgnNative.rgnReady()
                                && id.get(ValueLayout.JAVA_LONG, 0) <= 3, "immutable batch view");
                        var changed = RgnIncrementalUpdateReport.allocate(local);
                        int code = RgnNative.rgnIncrementalDelegateMutate(context, child(state), changed);
                        var out = output.reinterpret(RgnIncrementalAlgorithmUpdate.sizeof());
                        RgnIncrementalAlgorithmUpdate.status(out, rejectAfterMutation
                            ? RgnNative.rgnIncrementalRefused() : RgnIncrementalUpdateReport.status(changed));
                        RgnIncrementalAlgorithmUpdate.problem(out, RgnIncrementalUpdateReport.problem(changed));
                        snapshot(RgnIncrementalAlgorithmUpdate.snapshot(out), RgnIncrementalUpdateReport.current(changed));
                        return code;
                    }
                }), arena));
            RgnIncrementalAlgorithmDefinition.copy(definition, RgnSearchCopyAlgorithm.allocate(
                (state, context, path, capacity) -> contain(() -> {
                    token = context; ++copied;
                    try (var local = Arena.ofConfined()) {
                        if (badCopy == 2) RgnNative.rgnIncrementalDelegateRelease(context, child(state));
                        var childReport = RgnIncrementalReport.allocate(local);
                        var count = local.allocate(ValueLayout.JAVA_LONG);
                        int code = RgnNative.rgnIncrementalDelegateCopy(context, child(state), path, capacity, count, childReport);
                        if (code == RgnNative.rgnReady() && badCopy == 1)
                            RgnSearchPathStep.state(path.reinterpret(RgnSearchPathStep.sizeof()), 99);
                        return code;
                    }
                }), arena));
            RgnIncrementalAlgorithmDefinition.cancel(definition, RgnSearchCancelAlgorithm.allocate(
                state -> contain(() -> { ++cancelled; return RgnNative.rgnReady(); }), arena));
            RgnIncrementalAlgorithmDefinition.destroy(definition, RgnSearchCancelAlgorithm.allocate(
                state -> contain(() -> {
                    ++destroyed;
                    if (failDestroy) throw new IllegalStateException("retirement");
                    return RgnNative.rgnReady();
                }), arena));
            require(RgnNative.rgnIncrementalRegistryAdd(handle, key(arena, "host.delegate"), definition, report)
                == RgnNative.rgnReady(), "full generated callback factory registered");
        }
        private static long child(MemorySegment state) { return state.reinterpret(8).get(ValueLayout.JAVA_LONG, 0); }
        @Override public void close() {
            require(created == destroyed, "all Java fixture states retired exactly once");
            require(RgnNative.rgnIncrementalRegistryDestroy(handle) == RgnNative.rgnReady(), "registry released after sessions");
            arena.close();
        }
    }
    private static void verifyRepair(Query query, Graph changed, boolean moving) {
        require(query.run() == RgnNative.rgnSearchFound() && query.cost() == 1, "native zero-cost route");
        try (var batch = new Changes(1, 2, 1, 0, 0)) {
            require(batch.status == RgnNative.rgnReady()
                && RgnSearchChangesReport.changedStates(batch.report) == 2, "canonical owned changes");
            require(RgnNative.rgnSearchChangesInspect(batch.handle, batch.report) == RgnNative.rgnReady(), "batch inspect");
            var result = query.update(changed, batch, 2, 100000);
            require(RgnIncrementalUpdateReport.status(result) == RgnNative.rgnIncrementalAccepted()
                && RgnIncrementalReport.episode(query.report) == 2, "repair adopted with explicit grant");
        }
        require(query.run() == RgnNative.rgnSearchFound() && query.cost() == 4
            && RgnRevision.revision(RgnIncrementalReport.graph(query.report)) == 2, "real route after arc deletion");
        var path = RgnSearchPathStep.allocateArray(3, query.arena);
        var count = query.arena.allocate(ValueLayout.JAVA_LONG);
        require(query.copy(path, 3, count) == RgnNative.rgnReady() && count.get(ValueLayout.JAVA_LONG, 0) == 3
            && RgnSearchPathStep.state(RgnSearchPathStep.asSlice(path, 1)) == 2
            && RgnSearchPathStep.action(RgnSearchPathStep.asSlice(path, 1)) == -17, "owned path preserves uint64 action bits");
        var result = query.reanchor(2, 3);
        require(RgnIncrementalUpdateReport.status(result) == (moving ? RgnNative.rgnIncrementalAccepted()
            : RgnNative.rgnIncrementalRequiresRestart()), "backend-specific moving-start capability");
        require(query.run() == RgnNative.rgnSearchFound() && query.cost() == (moving ? 3 : 4), "anchor refusal or repair data");
        query.refresh(4);
        require(query.run() == RgnNative.rgnSearchFound(), "native refresh retains correct graph");
    }
    private static void search() {
        for (var strategy : new String[]{"rgn.lpastar", "rgn.dstarlite", "rgn.dstar"}) {
            try (var first = new Graph(1, false); var next = new Graph(2, true);
                 var query = new Query(first, strategy, null)) {
                verifyRepair(query, next, !strategy.equals("rgn.lpastar"));
            }
            try (var first = new Graph(1, false); var next = new Graph(2, true);
                 var factory = new Factory(strategy); var query = new Query(first, "host.delegate", factory)) {
                verifyRepair(query, next, !strategy.equals("rgn.lpastar"));
                require(factory.created == 1 && factory.advanced > 0 && factory.mutated >= 3 && factory.copied > 0,
                    "full factory lifecycle delegates actual native solvers");
            }
        }
    }
    private static void contracts() {
        try (var graph = new Graph(1, false); var absent = new Query(graph, "missing", null)) {
            require(absent.opened == RgnNative.rgnUnsupported() && absent.handle.address() == 0, "unknown strategy no fallback");
        }
        for (var fault : new Fault[]{Fault.THROW, Fault.MISSING, Fault.MALFORMED}) {
            try (var graph = new Graph(1, false)) {
                graph.fault = fault;
                try (var query = new Query(graph, "rgn.lpastar", null)) {
                    int expected = fault == Fault.THROW ? RgnNative.rgnSearchCallbackFailure()
                        : fault == Fault.MISSING ? RgnNative.rgnSearchMissingData() : RgnNative.rgnSearchInvalidSource();
                    require(query.run() == expected, "source upcall status and malformed values contained");
                    if (fault == Fault.THROW) require(graph.failure instanceof IllegalStateException, "Java cause retained");
                }
            }
        }
        try (var old = new Graph(1, false); var invalid = new Changes(1, 1, 0)) {
            require(invalid.status == RgnNative.rgnInvalid() && invalid.handle.address() == 0, "invalid batch revision");
        }
        wireRecords();
    }
    private static void wireRecords() {
        try (var arena = Arena.ofConfined()) {
            var address = arena.allocate(ValueLayout.ADDRESS);
            var registries = RgnNavigationRegistries.allocate(arena);
            var context = RgnNavigationContextReport.allocate(arena);
            require(RgnNative.rgnNavigationContextCompositionWithRegistries(registries, MemorySegment.NULL,
                MemorySegment.NULL, address, context) == RgnNative.rgnInvalid(), "new capture symbol/descriptor");
            require(RgnNative.rgnNavigationContextGroundWithRegistries(registries, MemorySegment.NULL,
                MemorySegment.NULL, MemorySegment.NULL, 0, MemorySegment.NULL, MemorySegment.NULL,
                MemorySegment.NULL, address, context) == RgnNative.rgnInvalid(), "Ground capture descriptor");
            require(RgnNative.rgnNavigationContextVolumeWithRegistries(registries, MemorySegment.NULL,
                MemorySegment.NULL, MemorySegment.NULL, 0, MemorySegment.NULL, MemorySegment.NULL,
                MemorySegment.NULL, address, context) == RgnNative.rgnInvalid(), "Volume capture descriptor");
            var layers = RgnNavigationRepairLayers.allocate(arena);
            var assembly = RgnNavigationCompositionReport.allocate(arena);
            require(RgnNative.rgnNavigationProfileAssembleWithRepairLayers(MemorySegment.NULL, MemorySegment.NULL,
                MemorySegment.NULL, MemorySegment.NULL, layers, address, assembly) == RgnNative.rgnInvalid(),
                "new assembly descriptor, not a physical qualification");
            var override = RgnNavigationRepairOverride.allocate(arena);
            var report = RgnNavigationSectionReport.allocate(arena);
            require(RgnNative.rgnNavigationProfileResolveSectionsWithStrategies(
                        MemorySegment.NULL, MemorySegment.NULL, MemorySegment.NULL,
                        MemorySegment.NULL, MemorySegment.NULL, MemorySegment.NULL, override,
                        address, report) == RgnNative.rgnInvalid(),
                    "new request descriptor");
            var choice = RgnNavigationRepairProvenance.allocate(arena);
            choice.fill((byte)0x5a);
            require(RgnNative.rgnNavigationProfileInspectRepairChoice(MemorySegment.NULL, choice) == RgnNative.rgnInvalid()
                && RgnRevision.identity(RgnNavigationRepairProvenance.revision(choice)) == 0,
                "new provenance cleared on invalid input");
        }
    }
    private static void resources() {
        for (boolean custom : new boolean[]{false, true}) {
            try (var graph = new Graph(1, false); var factory = new Factory("rgn.dstarlite")) {
                String key = custom ? "host.delegate" : "rgn.dstarlite";
                Factory selected = custom ? factory : null;
                long exact;
                try (var query = new Query(graph, key, selected)) {
                    require(query.run() == RgnNative.rgnSearchFound(), "budget baseline");
                    exact = query.work();
                }
                for (boolean enough : new boolean[]{true, false}) {
                    try (var query = new Query(graph, key, selected, exact - (enough ? 0 : 1), 64, 256, 1 << 20, 65536)) {
                        require(query.run() == (enough ? RgnNative.rgnSearchFound() : RgnNative.rgnSearchWorkLimit()),
                            "original exact grant passes and one less fails");
                    }
                }
            }
        }
        for (var fault : new Fault[]{Fault.WORK, Fault.SCRATCH}) {
            try (var graph = new Graph(1, false)) {
                graph.fault = fault;
                try (var query = new Query(graph, "rgn.lpastar", null)) {
                    require(query.run() == (fault == Fault.WORK ? RgnNative.rgnSearchWorkLimit()
                        : RgnNative.rgnSearchMemoryLimit()), "ignored host resource failure stays latched");
                }
            }
        }
        try (var graph = new Graph(1, false); var factory = new Factory("rgn.dstarlite", 0);
             var query = new Query(graph, "host.delegate", factory)) {
            require(query.run() == RgnNative.rgnSearchMemoryLimit(), "delegation creation cap shared, not an independent query");
        }
    }
    private static void ownership() throws Exception {
        try (var graph = new Graph(1, false); var factory = new Factory("rgn.dstarlite");
             var query = new Query(graph, "host.delegate", factory)) {
            require(RgnNative.rgnIncrementalRegistryDestroy(factory.handle) == RgnNative.rgnAuthorityUnresolved(),
                "registry upcalls pinned by native session");
            var failure = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try (var arena = Arena.ofConfined()) {
                    var out = RgnIncrementalReport.allocate(arena);
                    require(RgnNative.rgnIncrementalRead(query.handle, out) == RgnNative.rgnWrongThread(), "native query confinement");
                } catch (Throwable error) { failure.set(error); }
            });
            thread.start(); thread.join();
            if (failure.get() != null) throw new AssertionError("foreign thread", failure.get());
            require(query.run() == RgnNative.rgnSearchFound(), "query remains usable");
            var out = query.arena.allocate(ValueLayout.JAVA_LONG); out.set(ValueLayout.JAVA_LONG, 0, 999);
            require(RgnNative.rgnIncrementalRemainingSteps(factory.token, out) == RgnNative.rgnStale()
                && out.get(ValueLayout.JAVA_LONG, 0) == 999, "expired algorithm token never writes");
            require(RgnNative.rgnSearchConsume(factory.consumerToken, 0) == RgnNative.rgnStale(), "expired consumer borrow");
            require(RgnNative.rgnSearchConsume(graph.token, 0) == RgnNative.rgnStale(), "expired graph borrow");
        }
        try (var graph = new Graph(1, false); var factory = new Factory("rgn.dstarlite")) {
            factory.throwCreate = true;
            try (var query = new Query(graph, "host.delegate", factory)) {
                require(query.run() == RgnNative.rgnSearchCallbackFailure(), "partial create failure terminal");
            }
            require(factory.created == 1 && factory.destroyed == 1 && factory.failure != null, "partial state retirement once");
            factory.throwCreate = false;
            try (var query = new Query(graph, "host.delegate", factory)) {
                require(RgnNative.rgnIncrementalCancel(query.handle, query.report) == RgnNative.rgnReady()
                    && query.phase() == RgnNative.rgnSearchCancelled() && factory.cancelled == 1, "cancel upcall");
            }
        }
        try (var first = new Graph(1, false); var next = new Graph(2, true);
             var factory = new Factory("rgn.dstarlite"); var query = new Query(first, "host.delegate", factory)) {
            require(query.run() == RgnNative.rgnSearchFound(), "before contradictory adoption");
            factory.rejectAfterMutation = true;
            try (var batch = new Changes(1, 2, 0, 1)) {
                var output = query.update(next, batch, 2, 100000);
                require(RgnIncrementalUpdateReport.status(output) == RgnNative.rgnIncrementalAccepted()
                    && query.phase() == RgnNative.rgnSearchCallbackFailure()
                    && RgnIncrementalReport.episode(query.report) == 2, "irreversible child adoption is safe terminal failure");
            }
            int calls = factory.advanced;
            require(query.run() == RgnNative.rgnSearchCallbackFailure() && factory.advanced == calls, "no hidden retry");
        }
        try (var graph = new Graph(1, false); var query = new Query(graph, "rgn.dstarlite", null)) {
            RgnNative.rgnIncrementalAdvance(query.handle, 1, query.report);
            revision(graph.epoch, 71, 2);
            require(query.run() == RgnNative.rgnSearchStale(), "graph metadata fences snapshots");
        }
    }
    private static void publication() {
        for (int mode = 0; mode < 4; ++mode) {
            try (var graph = new Graph(1, false); var factory = new Factory("rgn.dstarlite");
                 var query = new Query(graph, mode >= 2 ? "host.delegate" : "rgn.dstarlite",
                     mode >= 2 ? factory : null, 100000, 64, 256, 1 << 20, mode == 1 ? 0 : 65536)) {
                require(query.run() == RgnNative.rgnSearchFound(), "before atomic copy");
                if (mode >= 2) factory.badCopy = mode - 1;
                var out = RgnSearchPathStep.allocateArray(3, query.arena); out.fill((byte)0x5a);
                byte[] before = out.toArray(ValueLayout.JAVA_BYTE);
                var count = query.arena.allocate(ValueLayout.JAVA_LONG);
                int status = query.copy(out, mode == 0 ? 2 : 3, count);
                require(status != RgnNative.rgnReady() && Arrays.equals(before, out.toArray(ValueLayout.JAVA_BYTE)),
                    "small output, staging cap, bad path or mutation from copy never writes partial path");
                if (mode == 0) require(count.get(ValueLayout.JAVA_LONG, 0) == 3, "required copy capacity");
            }
        }
        try (var graph = new Graph(1, false); var factory = new Factory("rgn.dstarlite")) {
            factory.failDestroy = true;
            try (var query = new Query(graph, "host.delegate", factory)) {
                require(query.run() == RgnNative.rgnSearchFound(), "retirement fixture result");
            }
            require(RgnNative.rgnIncrementalRegistryInspect(factory.handle, factory.report) == RgnNative.rgnReady()
                && RgnSearchRegistryReport.retirementFailures(factory.report) == 1
                && factory.destroyed == 1 && factory.failure instanceof IllegalStateException, "retirement error contained once");
        }
    }
    public static void main(String[] args) throws Exception {
        FfmLibrary.load(Path.of(args[0]));
        switch (args[1]) {
            case "search" -> search();
            case "contracts" -> contracts();
            case "resources" -> resources();
            case "ownership" -> ownership();
            case "publication" -> publication();
            default -> throw new IllegalArgumentException("Unknown incremental FFM category: " + args[1]);
        }
        System.out.println("PASS incremental FFM " + args[1]);
    }
}

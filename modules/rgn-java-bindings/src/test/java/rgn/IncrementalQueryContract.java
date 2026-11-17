// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.WrongThreadException;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.file.Path;
import java.util.List;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.runtime.NativeLibrary;
import rgn.internal.jni.navigation.search.BoundIncrementalQuery;
import rgn.internal.jni.navigation.search.BoundSearchChanges;
import rgn.internal.jni.navigation.search.NativeChanges;
import rgn.navigation.search.IncrementalQuery;
import rgn.navigation.search.RevisableSearchGraph;
import rgn.navigation.search.SearchChanges;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.search.SearchSpace;
import rgn.support.Revision;
import rgn.support.Status;

/** Public native graph/batch/session facade, without a Java solver. */
public final class IncrementalQueryContract {
    private IncrementalQueryContract() {}
    private static IncrementalQuery.Build open(RevisableSearchGraph graph,
                                               IncrementalQuery.Open input) {
        var built = IncrementalQuery.open(graph, input);
        if (built.query().isPresent())
            require(built.query().orElseThrow() instanceof BoundIncrementalQuery,
                    "actual JNI incremental owner");
        return built;
    }
    private static SearchChanges.Build create(Revision from, Revision to, long[] states,
                                              SearchChanges.Limits limits) {
        var built = SearchChanges.create(from, to, states, limits);
        if (built.changes().isPresent())
            require(built.changes().orElseThrow() instanceof BoundSearchChanges,
                    "actual shared JNI batch");
        return built;
    }
    private static void require(boolean value, String reason) {
        if (!value)
            throw new AssertionError(reason);
    }
    private enum Fault { NONE, THROW, WORK, SCRATCH, MISSING, WIRE }
    static final class Graph implements RevisableSearchGraph {
        long version;
        final boolean blocked;
        Fault fault = Fault.NONE;
        SearchSpace.Context captured;
        Sink sink;
        MemorySegment scratch;
        Runnable onPresence;
        boolean metadataThrows;
        int calls;
        final IllegalStateException error = new IllegalStateException("graph failure");
        Graph(long version, boolean blocked) {
            this.version = version;
            this.blocked = blocked;
        }
        public Revision revision() {
            if (metadataThrows)
                throw error;
            return new Revision(71, version);
        }
        public SearchSpace.Availability exhaustion() { return SearchSpace.Availability.READY; }
        public Presence presence(long state, SearchSpace.Context context) {
            ++calls;
            captured = context;
            if (onPresence != null)
                onPresence.run();
            if (fault == Fault.THROW)
                throw error;
            if (fault == Fault.WORK)
                context.consume(Long.MAX_VALUE);
            if (fault == Fault.SCRATCH) {
                try {
                    context.allocate(1 << 24, 8);
                } catch (SearchException refusal) {
                    require(refusal.status() == Status.MEMORY_LIMIT, "native scratch refusal");
                }
            } else {
                scratch = context.allocate(8, 8);
                scratch.set(ValueLayout.JAVA_LONG, 0, 19);
            }
            return new Presence(fault == Fault.MISSING ? SearchSpace.Availability.MISSING_DATA
                                                       : SearchSpace.Availability.READY,
                                state >= 0 && state < 4);
        }
        public Bound estimate(long from, long to, SearchSpace.Context context) {
            captured = context;
            context.consume(1);
            return new Bound(SearchSpace.Availability.READY, 0);
        }
        public SearchSpace.Availability arcs(long state, Adjacency direction, Sink output,
                                             SearchSpace.Context context) {
            captured = context;
            sink = output;
            long[][] edges = {{0, 1, 10}, {1, 3, 13}, {0, 2, -17}, {2, 3, 23}};
            double[] costs = {0, 1, 1, 3};
            for (int i = 0; i < edges.length; ++i) {
                if (blocked && i == 0)
                    continue;
                var row = edges[i];
                if ((direction == Adjacency.OUTGOING ? row[0] : row[1]) != state)
                    continue;
                try {
                    if (!output.offer(new Arc(row[0], row[1], row[2], costs[i], 4)))
                        break;
                } catch (SearchException refused) {
                    if (fault != Fault.WIRE)
                        throw refused;
                    require(refused.status() == Status.MEMORY_LIMIT,
                            "ignored visited-wire refusal");
                }
            }
            return SearchSpace.Availability.READY;
        }
    }
    static IncrementalQuery.Request request(long initial, long version) {
        return new IncrementalQuery.Request(initial, 3, new Revision(501, version));
    }
    static IncrementalQuery.Open input(String key, long work, long wire, long callback, int path,
                                       long output) {
        return new IncrementalQuery.Open(
            key, request(0, 1), new IncrementalQuery.Limits(64, 256, 1 << 20, 65536, 64), work, 128,
            output, new SearchQuery.TransportLimits(wire, callback, path));
    }
    static IncrementalQuery.Open input(String key) {
        return input(key, 100000, 16384, 4096, 128, 65536);
    }
    static SearchChanges.Build changes(long from, long to, long... states) {
        var limits = new SearchChanges.Limits(64, 512, 65536, 100000, 8192);
        return create(new Revision(71, from), new Revision(71, to), states, limits);
    }
    static IncrementalQuery.Report run(IncrementalQuery query) {
        var result = query.read();
        for (int i = 0; i < 128 && result.search().phase() == SearchQuery.Phase.IN_PROGRESS; ++i)
            result = query.advance(1);
        require(result.search().phase() != SearchQuery.Phase.IN_PROGRESS,
                "bounded fixture finishes");
        return result;
    }
    private static void search() {
        for (var key : new String[] {"rgn.lpastar", "rgn.dstarlite", "rgn.dstar"}) {
            var first = new Graph(1, false);
            var next = new Graph(2, true);
            var built = open(first, input(key));
            require(built.report().search().status() == Status.READY, "public native open");
            try (var query = built.query().orElseThrow()) {
                require(run(query).search().cost() == 1, "zero-cost arc native route");
                require(query.read().search().wireBytes() > 0 &&
                            query.read().search().wireBytes() <=
                                input(key).transport().maximumWireBytes(),
                        "actual native incremental conversion metrics");
                long[] ids = {1, 0, 0};
                var batch = create(new Revision(71, 1), new Revision(71, 2), ids,
                                   new SearchChanges.Limits(64, 512, 65536, 100000, 8192));
                ids[0] = 99;
                try (var changes = batch.changes().orElseThrow()) {
                    require(changes.inspect().changedStates() == 2, "owned canonical batch");
                    var mutation = query.update(next, changes, request(0, 2), 100000);
                    require(mutation.status() == Status.READY &&
                                mutation.disposition() == IncrementalQuery.Disposition.ACCEPTED &&
                                mutation.current().episode() == 2,
                            "explicit episode adopted");
                }
                first.version = 99;
                var repaired = run(query);
                require(repaired.search().phase() == SearchQuery.Phase.FOUND &&
                            repaired.search().cost() == 4 &&
                            repaired.graph().equals(new Revision(71, 2)),
                        "new snapshot, old graph retired");
                var copy = query.copyPath();
                require(copy.report().search().status() == Status.READY &&
                            copy.requiredSteps() == 3 &&
                            copy.path()
                                .stream()
                                .map(SearchQuery.Step::state)
                                .toList()
                                .equals(List.of(0L, 2L, 3L)) &&
                            copy.path().get(0).action().isEmpty() &&
                            copy.path().get(1).action().orElseThrow() == -17,
                        "owned native path and uint64 bits");
                try {
                    copy.path().clear();
                    throw new AssertionError("mutable path");
                } catch (UnsupportedOperationException expected) {
                }
                var anchor = query.reanchor(request(2, 3), 100000);
                boolean moving = !key.equals("rgn.lpastar");
                require(anchor.disposition() ==
                                (moving ? IncrementalQuery.Disposition.ACCEPTED
                                        : IncrementalQuery.Disposition.REQUIRES_RESTART) &&
                            anchor.status() == (moving ? Status.READY : Status.UNSUPPORTED),
                        "native backend capability");
                require(run(query).search().cost() == (moving ? 3 : 4),
                        "reanchor or old publication");
                require(query.refresh(request(moving ? 2 : 0, 4), 100000).disposition() ==
                            IncrementalQuery.Disposition.ACCEPTED,
                        "explicit refresh");
                require(run(query).search().phase() == SearchQuery.Phase.FOUND,
                        "refresh solved natively");
            }
        }
        var graph = new Graph(1, false);
        var next = new Graph(2, true);
        try (var first = open(graph, input("rgn.dstarlite")).query().orElseThrow();
             var second = open(graph, input("rgn.dstar")).query().orElseThrow()) {
            run(first);
            var before = run(second);
            try (var batch = changes(1, 2, 0, 1).changes().orElseThrow()) {
                require(first.update(next, batch, request(0, 2), 100000).disposition() ==
                                IncrementalQuery.Disposition.ACCEPTED,
                        "first session adopts the immutable batch");
                var refused = second.update(next, batch, request(0, 2), 0);
                require(refused.status() == Status.WORK_LIMIT &&
                            refused.disposition() == IncrementalQuery.Disposition.REFUSED &&
                            refused.current().graph().equals(before.graph()) &&
                            refused.current().episode() == before.episode() &&
                            refused.current().grantWork() == before.grantWork() &&
                            second.copyPath().path().get(1).state() == 1,
                        "one session's refused repair preserves its own path and grant");
                require(second.update(next, batch, request(0, 2), 100000).disposition() ==
                            IncrementalQuery.Disposition.ACCEPTED,
                        "second session can explicitly adopt the same batch afterward");
            }
            require(run(first).search().cost() == 4 && run(second).search().cost() == 4,
                    "shared batch may retire before search completion");
        }
    }
    private static void contracts() {
        var absent = open(new Graph(1, false), input("missing"));
        require(absent.query().isEmpty() && absent.report().search().status() == Status.UNSUPPORTED,
                "unknown key no fallback");
        require(changes(1, 1, 0).changes().isEmpty(), "invalid batch revision no owner");
        try (var empty = changes(1, 2).changes().orElseThrow()) {
            require(empty.inspect().changedStates() == 0,
                    "empty immutable change set is not an absent owner");
        }
        for (var fault : new Fault[] {Fault.THROW, Fault.MISSING}) {
            var graph = new Graph(1, false);
            graph.fault = fault;
            try (var query = open(graph, input("rgn.lpastar")).query().orElseThrow()) {
                require(run(query).search().phase() == (fault == Fault.THROW
                                                            ? SearchQuery.Phase.CALLBACK_FAILURE
                                                            : SearchQuery.Phase.MISSING_DATA),
                        "host failure distinguished from no path");
                if (fault == Fault.THROW)
                    require(query.callbackFailure().orElseThrow() == graph.error,
                            "original cause retained");
            }
        }
        var graph = new Graph(1, false);
        graph.metadataThrows = true;
        var bad = open(graph, input("rgn.lpastar"));
        try (var query = bad.query().orElse(null)) {
            require(bad.report().search().callbackFailure().orElseThrow() == graph.error,
                    "metadata exception contained");
        }
        try (var query = open(new Graph(1, false), input("rgn.lpastar")).query().orElseThrow();
             var batch = changes(1, 2, 0, 1).changes().orElseThrow()) {
            var old = run(query);
            var denied = query.update(new Graph(2, true), batch, request(0, 1), 100000);
            require(denied.disposition() == IncrementalQuery.Disposition.INVALID_UPDATE &&
                        denied.status() == Status.INVALID,
                    "request revision not silently renewed");
            var current = query.read();
            require(current.episode() == old.episode() && current.grantWork() == old.grantWork() &&
                        query.copyPath().path().get(1).state() == 1,
                    "preflight refusal retains old data/grant");
            var broken = new Graph(2, true);
            broken.metadataThrows = true;
            var failed = query.update(broken, batch, request(0, 2), 100000);
            require(failed.disposition() != IncrementalQuery.Disposition.ACCEPTED &&
                        failed.current().search().callbackFailure().orElseThrow() == broken.error &&
                        query.read().graph().equals(new Revision(71, 1)),
                    "failed candidate does not replace live source");
        }
    }
    private static void resources() {
        {
            var controls = NativeChanges.controls();
            long bytes = controls.createWireBytes() + 2 * controls.stateBytes();
            var exactLimits =
                new SearchChanges.Limits(2, 2 * controls.stateBytes(), 65536, 100000, bytes);
            var built =
                create(new Revision(71, 1), new Revision(71, 2), new long[] {0, 1}, exactLimits);
            try (var batch = built.changes().orElseThrow()) {
                require(built.report().wireBytes() == bytes &&
                            built.report().inputBytes() == 2 * controls.stateBytes(),
                        "exact native batch wire and staging measurements");
                require(batch.inspect().wireBytes() == controls.inspectWireBytes(),
                        "inspection reports its own native records");
            }
            var refused = create(
                new Revision(71, 1), new Revision(71, 2), new long[] {0, 1},
                new SearchChanges.Limits(2, 2 * controls.stateBytes(), 65536, 100000, bytes - 1));
            require(refused.changes().isEmpty() &&
                        refused.report().status() == Status.MEMORY_LIMIT &&
                        refused.report().work() == 0,
                    "wire one-byte-short refuses before native conversion");
        }
        long exact;
        try (var query = open(new Graph(1, false), input("rgn.dstarlite")).query().orElseThrow()) {
            require(run(query).search().phase() == SearchQuery.Phase.FOUND, "budget baseline");
            exact = query.read().grantWork();
        }
        for (boolean enough : new boolean[] {true, false}) {
            try (var query =
                     open(new Graph(1, false),
                          input("rgn.dstarlite", exact - (enough ? 0 : 1), 16384, 4096, 128, 65536))
                         .query()
                         .orElseThrow()) {
                require(run(query).search().phase() ==
                            (enough ? SearchQuery.Phase.FOUND : SearchQuery.Phase.WORK_LIMIT),
                        "original exact grant, no hidden growth");
            }
        }
        for (var fault : new Fault[] {Fault.WORK, Fault.SCRATCH, Fault.WIRE}) {
            var graph = new Graph(1, false);
            graph.fault = fault;
            try (var query = open(graph, input("rgn.lpastar", 100000, 16384,
                                               fault == Fault.WIRE ? 64 : 4096, 128, 65536))
                                 .query()
                                 .orElseThrow()) {
                require(run(query).search().phase() == (fault == Fault.WORK
                                                            ? SearchQuery.Phase.WORK_LIMIT
                                                            : SearchQuery.Phase.MEMORY_LIMIT),
                        "ignored work/scratch/visited-wire refusal stays terminal");
            }
        }
        require(open(new Graph(1, false), input("rgn.lpastar", 100000, 0, 4096, 128, 65536))
                        .report()
                        .search()
                        .status() == Status.MEMORY_LIMIT,
                "wire preflight before publication");
        var from = new Revision(71, 1);
        var to = new Revision(71, 2);
        long[] states = {0, 1};
        require(create(from, to, states, new SearchChanges.Limits(1, 512, 65536, 100000, 8192))
                        .report()
                        .phase() == SearchChanges.Phase.STATE_LIMIT,
                "batch input count bound");
        for (var limits :
             new SearchChanges.Limits[] {new SearchChanges.Limits(64, 8, 65536, 100000, 8192),
                                         new SearchChanges.Limits(64, 512, 0, 100000, 8192),
                                         new SearchChanges.Limits(64, 512, 65536, 100000, 0)}) {
            var built = create(from, to, states, limits);
            require(built.changes().isEmpty() && built.report().status() == Status.MEMORY_LIMIT,
                    "batch byte caps no owner");
        }
        require(create(from, to, states, new SearchChanges.Limits(64, 512, 65536, 0, 8192))
                        .report()
                        .phase() == SearchChanges.Phase.WORK_LIMIT,
                "batch native conversion work bound");
    }
    private static void ownership() throws Exception {
        var graph = new Graph(1, false);
        var query = open(graph, input("rgn.dstarlite")).query().orElseThrow();
        try (query; var batch = changes(1, 2, 0, 1).changes().orElseThrow()) {
            boolean[] triedCreate = {false};
            graph.onPresence = () -> {
                require(query.callbackFailure().isEmpty(), "pure diagnostic during callback");
                try {
                    query.read();
                    throw new AssertionError("reentrant query accepted");
                } catch (SearchException refusal) {
                    require(refusal.status() == Status.REENTRANT,
                            "same owner callback reentry refused");
                }
                if (!triedCreate[0]) {
                    triedCreate[0] = true;
                    var refused = changes(1, 2, 0);
                    require(refused.changes().isEmpty() &&
                                refused.report().status() == Status.REENTRANT &&
                                refused.report().phase() == SearchChanges.Phase.NOT_STARTED,
                            "no invented native batch phase before entry");
                }
            };
            run(query);
            try {
                graph.captured.remainingWork();
                throw new AssertionError("expired context");
            } catch (IllegalStateException expected) {
            }
            try {
                graph.sink.offer(new RevisableSearchGraph.Arc(0, 1, 0, 1, 0));
                throw new AssertionError("expired sink");
            } catch (IllegalStateException expected) {
            }
            try {
                graph.scratch.get(ValueLayout.JAVA_LONG, 0);
                throw new AssertionError("expired scratch");
            } catch (IllegalStateException expected) {
            }
            var failure = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    try {
                        query.read();
                        throw new AssertionError("foreign query thread");
                    } catch (WrongThreadException expected) {
                    }
                    try {
                        batch.close();
                        throw new AssertionError("foreign batch thread");
                    } catch (WrongThreadException expected) {
                    }
                } catch (Throwable error) {
                    failure.set(error);
                }
            });
            thread.start();
            thread.join();
            if (failure.get() != null)
                throw new AssertionError("foreign access", failure.get());
            var next = new Graph(2, true);
            int[] borrowedRefusals = {0};
            next.onPresence = () -> {
                try {
                    batch.close();
                    throw new AssertionError("borrowed batch closed");
                } catch (SearchException refused) {
                    require(refused.status() == Status.REENTRANT, "batch borrowed for update");
                    ++borrowedRefusals[0];
                }
            };
            require(query.update(next, batch, request(0, 2), 100000).disposition() ==
                        IncrementalQuery.Disposition.ACCEPTED,
                    "updates retain candidate callbacks");
            require(borrowedRefusals[0] > 0,
                    "borrowed-batch close attempted inside real update callback");
            next.onPresence = null;
            require(run(query).search().cost() == 4, "usable after refusals");
            require(query.cancel().search().phase() == SearchQuery.Phase.CANCELLED,
                    "native cancel");
        }
        query.close();
        try {
            query.read();
            throw new AssertionError("closed query");
        } catch (IllegalStateException expected) {
        }
        var broken = new Graph(1, false);
        broken.fault = Fault.THROW;
        var failed = open(broken, input("rgn.lpastar")).query().orElseThrow();
        run(failed);
        failed.close();
        require(failed.callbackFailure().orElseThrow() == broken.error, "cause survives close");
    }
    private static void publication() {
        var graph = new Graph(1, false);
        try (var query = open(graph, input("rgn.dstarlite")).query().orElseThrow()) {
            require(run(query).search().phase() == SearchQuery.Phase.FOUND,
                    "a complete route exists before the source changes");
            graph.version = 2;
            var stale = query.copyPath();
            require(stale.report().search().status() == Status.STALE && stale.path().isEmpty(),
                    "stale source cannot publish the previous route");
        }
        for (boolean pathLimit : new boolean[] {true, false}) {
            try (var query =
                     open(new Graph(1, false), input("rgn.dstarlite", 100000, 16384, 4096,
                                                     pathLimit ? 2 : 128, pathLimit ? 65536 : 0))
                         .query()
                         .orElseThrow()) {
                var old = run(query);
                var copy = query.copyPath();
                require(copy.path().isEmpty() && copy.requiredSteps() == 3 &&
                            copy.report().search().status() == Status.MEMORY_LIMIT,
                        "path/staging limits never publish partial Java path");
                if (pathLimit)
                    require(query.read().grantWork() == old.grantWork(),
                            "preflight copy cap spends no native work");
            }
        }
        try (var query = open(new Graph(1, false), input("rgn.lpastar")).query().orElseThrow()) {
            require(query.copyPath().path().isEmpty(), "unfinished query no fake output");
            var old = run(query);
            var denied = query.refresh(request(0, 2), 0);
            require(denied.disposition() == IncrementalQuery.Disposition.REFUSED &&
                        denied.status() == Status.WORK_LIMIT &&
                        denied.current().episode() == old.episode() &&
                        denied.current().grantWork() == old.grantWork() &&
                        query.copyPath().path().size() == 3,
                    "zero-grant preflight keeps old publication");
        }
        long repairWork;
        try (var query = open(new Graph(1, false), input("rgn.lpastar")).query().orElseThrow();
             var batch = changes(1, 2, 0, 1).changes().orElseThrow()) {
            run(query);
            require(query.update(new Graph(2, true), batch, request(0, 2), 100000).disposition() ==
                        IncrementalQuery.Disposition.ACCEPTED,
                    "measure real repair grant");
            repairWork = run(query).grantWork();
        }
        try (var query = open(new Graph(1, false), input("rgn.lpastar")).query().orElseThrow();
             var batch = changes(1, 2, 0, 1).changes().orElseThrow()) {
            run(query);
            var accepted = query.update(new Graph(2, true), batch, request(0, 2), repairWork - 1);
            require(accepted.disposition() == IncrementalQuery.Disposition.ACCEPTED &&
                        run(query).search().phase() == SearchQuery.Phase.WORK_LIMIT &&
                        query.copyPath().path().isEmpty(),
                    "accepted failed episode invalidates old publication, no silent grant");
        }
    }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        switch (args[1]) {
        case "search" -> search();
        case "contracts" -> contracts();
        case "resources" -> resources();
        case "ownership" -> ownership();
        case "publication" -> publication();
        default ->
            throw new IllegalArgumentException("Unknown incremental query category: " + args[1]);
        }
        System.out.println("PASS incremental public query " + args[1]);
    }
}

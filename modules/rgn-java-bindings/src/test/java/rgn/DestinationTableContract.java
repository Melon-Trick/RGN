// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.MemorySegment;
import java.nio.file.Path;
import java.util.List;
import java.util.concurrent.atomic.AtomicReference;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.field.DestinationField;
import rgn.navigation.field.DestinationTable;
import rgn.navigation.field.DestinationTable.Input;
import rgn.navigation.field.DestinationTable.ReadLimits;
import rgn.navigation.search.RevisableSearchGraph;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchSpace;
import rgn.support.Revision;
import rgn.support.Status;

/** Public graph-backed tables; physical field execution remains in DestinationFieldContract. */
public final class DestinationTableContract {
    private static final long MIDDLE = 1L << 40, ROOT = -17;
    private static final Revision REVISION = new Revision(811, 1);
    private static final ReadLimits READ = new ReadLimits(4096, 0, 10000);
    private DestinationTableContract() {}
    private static void require(boolean value, String reason) {
        if (!value)
            throw new AssertionError(reason);
    }
    private static void rejects(Runnable operation) {
        try {
            operation.run();
            throw new AssertionError("expected refusal");
        } catch (IllegalStateException expected) {
        }
    }
    private static final class Graph implements RevisableSearchGraph {
        final List<Arc> edges;
        long calls, incoming, outgoing;
        SearchSpace.Context captured;
        Sink sink;
        SearchSpace.Availability availability = SearchSpace.Availability.READY;
        RuntimeException error;
        RuntimeException revisionError;
        long scratchBytes;
        MemorySegment scratch;
        boolean invalid, stale, exhausted;
        Runnable during;
        Graph(boolean chain) {
            edges = chain ? List.of(new Arc(0, MIDDLE, -5, 0, 0), new Arc(MIDDLE, ROOT, 99, 1, 0))
                          : List.of(new Arc(0, MIDDLE, -5, 0, 0), new Arc(MIDDLE, 0, -6, 0, 0),
                                    new Arc(MIDDLE, ROOT, 99, 2, 0), new Arc(0, ROOT, 77, 4, 0));
        }
        public Revision revision() {
            if (revisionError != null)
                throw revisionError;
            return stale ? new Revision(811, ++calls) : REVISION;
        }
        public SearchSpace.Availability exhaustion() { return availability; }
        public Presence presence(long state, SearchSpace.Context context) {
            ++calls;
            captured = context;
            require(!exhausted, "table must not call retired graph");
            context.consume(1);
            if (scratchBytes != 0)
                scratch = context.allocate(scratchBytes, Long.BYTES);
            if (during != null)
                during.run();
            if (error != null)
                throw error;
            return new Presence(SearchSpace.Availability.READY,
                                state == 0 || state == MIDDLE || state == ROOT);
        }
        public Bound estimate(long from, long to, SearchSpace.Context context) {
            return new Bound(SearchSpace.Availability.READY, 0);
        }
        public SearchSpace.Availability arcs(long state, Adjacency direction, Sink output,
                                             SearchSpace.Context context) {
            ++calls;
            captured = context;
            sink = output;
            require(!exhausted, "table must not retain graph callbacks");
            context.consume(1);
            if (direction == Adjacency.INCOMING)
                ++incoming;
            else
                ++outgoing;
            for (var edge : edges) {
                if ((direction == Adjacency.INCOMING ? edge.target() : edge.from()) != state)
                    continue;
                var offered =
                    invalid ? new Arc(edge.from(), edge.target(), edge.action(), -1, 0) : edge;
                if (!output.offer(offered))
                    break;
            }
            return SearchSpace.Availability.READY;
        }
    }
    private static Input input() {
        return new Input(ROOT, new SearchQuery.Limits(16, 32, 1 << 20), 1000000, 65536, 4096);
    }
    private static DestinationTable table(Graph graph) {
        var built = DestinationTable.build(graph, input());
        require(built.status() == Status.READY && built.table().isPresent(),
                "native table build " + built);
        return built.table().orElseThrow();
    }
    private static void composition() {
        var graph = new Graph(false);
        try (var table = table(graph)) {
            var first = table.lookup(0, REVISION, READ);
            require(first.status() == Status.READY &&
                        first.step().orElseThrow().target() == MIDDLE &&
                        first.step().orElseThrow().action() == -5,
                    "uint64 IDs and original actions preserved");
            require(table.lookup(MIDDLE, REVISION, READ).step().orElseThrow().target() == ROOT,
                    "zero-cost cycle still has progress to root");
            require(table.lookup(ROOT, REVISION, READ).status() == Status.READY &&
                        table.lookup(ROOT, REVISION, READ).step().isEmpty(),
                    "root is distinct from no path");
            require(table.lookup(999, REVISION, READ).status() == Status.NO_PATH &&
                        graph.incoming > 0 && graph.outgoing == 0,
                    "native reverse incoming traversal");
            var stats = table.statistics(4096).statistics().orElseThrow();
            require(stats.graph().equals(REVISION) && stats.states() == 3 &&
                        stats.destination() == ROOT && stats.traversal().sourceCalls() > 0 &&
                        stats.table().residentBytes() > 0 && stats.ownerBytes() > 0,
                    "full native table and traversal statistics");
            require(!(table instanceof DestinationField),
                    "abstract table has no physical source capability");
        }
    }
    private static void contracts() {
        for (int mode = 0; mode < 4; ++mode) {
            var graph = new Graph(false);
            var error = new IllegalArgumentException("original graph failure");
            if (mode == 0)
                graph.availability = SearchSpace.Availability.MISSING_DATA;
            if (mode == 1)
                graph.error = error;
            if (mode == 2)
                graph.invalid = true;
            if (mode == 3)
                graph.stale = true;
            var built = DestinationTable.build(graph, input());
            var status = switch (mode) {
            case 0 -> Status.MISSING_DATA;
            case 1 -> Status.CALLBACK_FAILURE;
            case 2 -> Status.INVALID;
            default -> Status.STALE;
            };
            require(built.status() == status && built.table().isEmpty(),
                    "failed graph cannot publish " + mode + ": " + built);
            if (mode == 1)
                require(built.callbackFailure().orElseThrow() == error,
                        "original callback cause");
        }
        try (var table = table(new Graph(false))) {
            require(table.lookup(0, new Revision(811, 2), READ).status() == Status.STALE,
                    "explicit expected revision");
        }
        var graph = new Graph(true);
        graph.error = new SearchQuery.SearchException(Status.MISSING_DATA);
        var refusal = DestinationTable.build(graph, input());
        require(refusal.status() == Status.MISSING_DATA && refusal.callbackFailure().isEmpty(),
                "explicit host refusal uses its status rather than retaining an exception");
        var metadata = new IllegalStateException("original metadata failure");
        graph.revisionError = metadata;
        var invalid = DestinationTable.build(graph, input());
        require(invalid.status() == Status.INVALID && invalid.table().isEmpty()
                    && invalid.callbackFailure().orElseThrow() == metadata,
                "invalid revision preserves the original metadata cause");
    }
    private static void resources() {
        var graph = new Graph(true);
        var measured = DestinationTable.build(graph, input());
        var stats = measured.statistics().orElseThrow();
        measured.table().orElseThrow().close();
        var exact = new Input(ROOT, new SearchQuery.Limits(3, 1, stats.table().peakBytes()),
                              stats.work(), measured.wireBytes(), 4096);
        var built = DestinationTable.build(graph, exact);
        require(built.status() == Status.READY, "exact table and wire caps " + built);
        try (var table = built.table().orElseThrow()) {
            var lookup = table.lookup(0, REVISION, READ);
            long wire = lookup.wireBytes();
            require(table.lookup(0, REVISION, new ReadLimits(wire, 0, lookup.work())).status() ==
                        Status.READY,
                    "exact lookup grant/wire");
            var shortLookup = table.lookup(0, REVISION, new ReadLimits(wire - 1, 0, 10000));
            require(shortLookup.status() == Status.MEMORY_LIMIT && shortLookup.step().isEmpty() &&
                        shortLookup.work() == 0, "no partial lookup on short wire");
            require(
                table.lookup(0, REVISION, new ReadLimits(wire, 0, lookup.work() - 1)).status() ==
                    Status.WORK_LIMIT,
                "no renewed lookup grant");
            var inspection = table.statistics(READ.maximumWireBytes());
            long reportBytes = inspection.wireBytes();
            require(table.statistics(reportBytes).equals(inspection), "exact inspection wire");
            var shortInspection = table.statistics(reportBytes - 1);
            require(shortInspection.status() == Status.MEMORY_LIMIT &&
                        shortInspection.statistics().isEmpty(), "no partial inspection on short wire");
        }
        for (int mode = 0; mode < 6; ++mode) {
            var less =
                new Input(ROOT,
                          new SearchQuery.Limits(mode == 0 ? 2 : 3, mode == 1 ? 0 : 1,
                                                 stats.table().peakBytes() - (mode == 2 ? 1 : 0)),
                          stats.work() - (mode == 3 ? 1 : 0),
                          measured.wireBytes() - (mode == 4 ? 1 : 0), mode == 5 ? 0 : 4096);
            var rejected = DestinationTable.build(new Graph(true), less);
            require(rejected.status() == (mode == 3 ? Status.WORK_LIMIT : Status.MEMORY_LIMIT) &&
                        rejected.table().isEmpty(),
                    "short native/wire/callback cap " + mode + " " + rejected);
        }
        var scratch = new Graph(true);
        scratch.scratchBytes = 32;
        var ordinary = input();
        var exactCallback =
            new Input(ROOT, ordinary.limits(), ordinary.work(), ordinary.maximumWireBytes(), 60);
        var withScratch = DestinationTable.build(scratch, exactCallback);
        require(withScratch.status() == Status.READY, "graph wire and native scratch are separate");
        try (var table = withScratch.table().orElseThrow()) {
            require(!scratch.scratch.scope().isAlive()
                        && table.lookup(0, REVISION, READ).status() == Status.READY,
                    "callback scratch ends before table publication");
        }
        var shortCallback =
            new Input(ROOT, ordinary.limits(), ordinary.work(), ordinary.maximumWireBytes(), 59);
        var shortResult = DestinationTable.build(scratch, shortCallback);
        require(shortResult.status() == Status.MEMORY_LIMIT && shortResult.table().isEmpty(),
                "one missing callback wire byte refuses the reverse graph");
    }
    private static void ownership() throws Exception {
        var graph = new Graph(false);
        try (var owner = table(graph)) {
            rejects(graph.captured::remainingWork);
            rejects(() -> graph.sink.offer(new RevisableSearchGraph.Arc(0, ROOT, 1, 1, 0)));
            graph.during = () -> {
                require(owner.statistics(4096).status() == Status.REENTRANT,
                        "peer native inspection refuses callbacks");
                rejects(owner::close);
                rejects(owner::share);
            };
            try (var second = table(graph)) {
                require(owner.lookup(0, REVISION, READ).status() == Status.READY,
                        "refusals preserved original owner");
            }
            var failure = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    owner.close();
                } catch (Throwable error) {
                    failure.set(error);
                }
            });
            thread.start();
            thread.join();
            require(failure.get() instanceof WrongThreadException &&
                        owner.statistics(4096).status() == Status.READY,
                    "wrong thread cannot retire table");
        }
    }
    private static void publication() {
        var graph = new Graph(false);
        try (var source = table(graph); var alias = source.share()) {
            long calls = graph.calls;
            graph.exhausted = true;
            source.close();
            System.gc();
            require(
                alias.lookup(0, REVISION, READ).step().orElseThrow().target() == MIDDLE &&
                    alias.lookup(ROOT, REVISION, READ).step().isEmpty() && graph.calls == calls,
                "independent table and alias after callback arenas and source handle are closed");
            require(alias.statistics(4096).statistics().orElseThrow().graph().equals(REVISION),
                    "stable immutable table report");
        }
    }
    public static void main(String[] args) throws Exception {
        NavigationContext.load(Path.of(args[0]));
        String category = args[args.length - 1];
        switch (category) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "resources" -> resources();
        case "ownership" -> ownership();
        case "publication" -> publication();
        default -> throw new IllegalArgumentException(category);
        }
        System.out.println("PASS generic destination table " + category);
    }
}

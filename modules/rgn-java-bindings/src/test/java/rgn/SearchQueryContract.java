// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.WrongThreadException;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.file.Path;
import java.util.List;
import java.util.concurrent.atomic.AtomicReference;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.search.SearchSpace;
import rgn.support.Revision;
import rgn.support.Status;

/** Public query/source facade. No Java solver or host-specific movement fixture. */
public final class SearchQueryContract {
    private SearchQueryContract() {}
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private enum Fault { NONE, THROW, WORK, SCRATCH, WIRE }
    private static final class Source implements SearchSpace {
        long version = 1, goal = 1;
        int evaluations, expansions, complete, chain;
        boolean empty, partial, missing, metadataThrows;
        Fault fault = Fault.NONE;
        Context captured;
        Sink sink;
        MemorySegment scratch;
        Runnable onEvaluate;
        final IllegalStateException error = new IllegalStateException("host source failure");
        public Revision revision() {
            if (metadataThrows)
                throw error;
            return new Revision(71, version);
        }
        public Availability exhaustion() {
            ++complete;
            return partial ? Availability.MISSING_DATA : Availability.READY;
        }
        public Evaluation evaluate(long state, Context context) {
            ++evaluations;
            captured = context;
            if (onEvaluate != null)
                onEvaluate.run();
            if (fault == Fault.THROW)
                throw error;
            require(context.remainingWork() > 0, "real native callback grant");
            if (fault == Fault.WORK)
                context.consume(Long.MAX_VALUE); // Deliberately ignored.
            if (fault == Fault.SCRATCH) {
                try {
                    context.allocate(1 << 24, 8);
                } catch (SearchException refused) {
                    require(refused.status() == Status.MEMORY_LIMIT, "native scratch refusal");
                }
            } else {
                scratch = context.allocate(16, 8);
                scratch.set(ValueLayout.JAVA_LONG, 0, 73);
                require(scratch.get(ValueLayout.JAVA_LONG, 0) == 73, "live bounded scratch");
            }
            return new Evaluation(missing ? Availability.MISSING_DATA : Availability.READY,
                                  state == goal, missing ? Double.NaN : 0);
        }
        public Availability expand(long state, Sink output, Context context) {
            ++expansions;
            sink = output;
            if (!empty) {
                if (chain > 0) {
                    if (state < chain - 1)
                        output.offer(new Transition(state + 1, state + 100, 1, 0));
                } else if (state == 0) {
                    if (output.offer(new Transition(goal, -17, 5, 4))) {
                        try {
                            output.offer(new Transition(2, Long.MIN_VALUE, 1, 0));
                        } catch (SearchException refused) {
                            if (fault != Fault.WIRE)
                                throw refused;
                            require(refused.status() == Status.MEMORY_LIMIT,
                                    "visited-wire cap refusal");
                        }
                    }
                } else if (state == 2)
                    output.offer(new Transition(goal, 201, 1, 0));
            }
            return Availability.READY;
        }
    }
    private static SearchQuery.Request request(String strategy, long work, long wire, long callback,
                                               int steps, long output) {
        return new SearchQuery.Request(strategy, 0, work, new SearchQuery.Limits(128, 256, 1 << 20),
                                       128, output,
                                       new SearchQuery.TransportLimits(wire, callback, steps));
    }
    private static SearchQuery.Request request(String strategy) {
        return request(strategy, 100000, 16384, 4096, 128, 65536);
    }
    private static SearchQuery open(Source source, SearchQuery.Request request) {
        var built = SearchQuery.open(source, request);
        require(built.report().status() == Status.READY && built.query().isPresent(),
                "native owner: " + built.report());
        require(built.query().orElseThrow().getClass().getPackageName().equals(
                    "rgn.internal.jni.navigation.search"),
                "public integrated entry uses the JNI owner facade");
        require(built.report().wireBytes() > 0 &&
                    built.report().wireBytes() <= request.transport().maximumWireBytes(),
                "real bounded native conversion metric");
        return built.query().orElseThrow();
    }
    private static SearchQuery.Report finish(SearchQuery query) {
        var report = query.read();
        for (int slice = 0; slice < 128 && report.phase() == SearchQuery.Phase.IN_PROGRESS &&
                            (report.status() == Status.READY || report.status() == Status.PLANNING);
             ++slice)
            report = query.advance(1);
        require(report.phase() != SearchQuery.Phase.IN_PROGRESS ||
                    report.status() != Status.PLANNING,
                "bounded fixture");
        return report;
    }
    private static void search() {
        for (String strategy : List.of("rgn.astar", "rgn.dijkstra")) {
            var source = new Source();
            source.goal = Long.MIN_VALUE;
            SearchQuery.Copy copied;
            try (var query = open(source, request(strategy))) {
                var result = finish(query);
                require(result.status() == Status.READY &&
                            result.phase() == SearchQuery.Phase.FOUND && result.pathSize() == 3 &&
                            result.cost() == 2 && result.revision().equals(new Revision(71, 1)),
                        "native optimum and provenance: " + result);
                require(result.statistics().sourceCalls() > 0 &&
                            result.statistics().expansions() > 0 &&
                            result.statistics().residentBytes() > 0 && source.evaluations > 0 &&
                            source.expansions > 0,
                        "physical native counters and real source calls");
                copied = query.copyPath();
                require(copied.report().status() == Status.READY && copied.requiredSteps() == 3 &&
                            copied.path().get(0).action().isEmpty() &&
                            copied.path().get(1).state() == 2 &&
                            copied.path().get(1).action().orElseThrow() == Long.MIN_VALUE &&
                            copied.path().get(2).state() == Long.MIN_VALUE &&
                            copied.path().get(2).cost() == 2,
                        "full uint64 bits and rounded prefixes");
            }
            require(copied.path().size() == 3, "copied values outlive query/stubs");
            try {
                copied.path().clear();
                throw new AssertionError("mutable result path");
            } catch (UnsupportedOperationException expected) {
            }
            for (boolean partial : new boolean[] {false, true}) {
                var unavailable = new Source();
                unavailable.empty = true;
                unavailable.partial = partial;
                try (var query = open(unavailable, request(strategy))) {
                    var result = finish(query);
                    require(result.phase() == (partial ? SearchQuery.Phase.MISSING_DATA
                                                       : SearchQuery.Phase.NO_PATH) &&
                                unavailable.complete > 0,
                            "exhaustion preserves completeness semantics");
                }
            }
        }
    }
    private static void contracts() {
        var source = new Source();
        source.missing = true;
        try (var query = open(source, request("rgn.astar"))) {
            require(finish(query).phase() == SearchQuery.Phase.MISSING_DATA,
                    "inapplicable NaN preserved");
        }
        for (String key : List.of("unknown", "clé", "\uD800")) {
            var untouched = new Source();
            var build = SearchQuery.open(untouched, request(key));
            require(build.query().isEmpty() &&
                        build.report().status() ==
                            (key.equals("\uD800") ? Status.INVALID : Status.UNSUPPORTED) &&
                        untouched.evaluations == 0,
                    "key validation and no fallback");
        }
        var badMetadata = new Source();
        badMetadata.metadataThrows = true;
        var failed = SearchQuery.open(badMetadata, request("rgn.astar"));
        require(failed.query().isEmpty() &&
                    failed.report().callbackFailure().orElseThrow() == badMetadata.error,
                "metadata exception contained before owner publication");
        var throwing = new Source();
        throwing.fault = Fault.THROW;
        var query = open(throwing, request("rgn.astar"));
        require(finish(query).phase() == SearchQuery.Phase.CALLBACK_FAILURE &&
                    query.callbackFailure().orElseThrow() == throwing.error,
                "host cause surfaced");
        query.close();
        require(query.callbackFailure().orElseThrow() == throwing.error,
                "cause retained after close");
        query.close();
    }
    private static void resources() {
        var untouched = new Source();
        var absent = SearchQuery.open(untouched, request("rgn.astar", 100000, 0, 4096, 128, 65536));
        require(absent.query().isEmpty() && absent.report().status() == Status.MEMORY_LIMIT &&
                    untouched.evaluations == 0,
                "wire refuses before native query/source");
        var noCallbacks = new Source();
        try (var query = open(noCallbacks, request("rgn.astar", 100000, 16384, 0, 128, 65536))) {
            require(finish(query).phase() == SearchQuery.Phase.MEMORY_LIMIT &&
                        noCallbacks.evaluations == 0,
                    "callback cap refuses before host evaluation");
        }
        for (Fault fault : new Fault[] {Fault.WORK, Fault.SCRATCH, Fault.WIRE}) {
            var source = new Source();
            source.fault = fault;
            try (var query = open(source, request("rgn.astar", 100000, 16384,
                                                  fault == Fault.WIRE ? 64 : 4096, 128, 65536))) {
                var result = finish(query);
                require(result.phase() == (fault == Fault.WORK ? SearchQuery.Phase.WORK_LIMIT
                                                               : SearchQuery.Phase.MEMORY_LIMIT),
                        "ignored resource refusal remains effective: " + fault + " " + result);
            }
        }
        for (int limit = 0; limit < 3; ++limit) {
            var source = new Source();
            var settings = new SearchQuery.Request(
                "rgn.astar", 0, 100000,
                new SearchQuery.Limits(limit == 0 ? 1 : 128, limit == 1 ? 1 : 256,
                                       limit == 2 ? 1 : 1 << 20),
                128, 65536, new SearchQuery.TransportLimits(16384, 4096, 128));
            try (var query = open(source, settings)) {
                var result = finish(query);
                require(result.phase() == (limit == 0   ? SearchQuery.Phase.STATE_LIMIT
                                           : limit == 1 ? SearchQuery.Phase.FRONTIER_LIMIT
                                                        : SearchQuery.Phase.MEMORY_LIMIT),
                        "distinct native quotas");
            }
        }
    }
    private static void ownership() throws Exception {
        var source = new Source();
        var query = open(source, request("rgn.astar"));
        source.onEvaluate = () -> {
            require(query.callbackFailure().isEmpty(),
                    "diagnostic metadata stays readable during callback");
            try {
                query.read();
                throw new AssertionError("reentrant query read");
            } catch (SearchException expected) {
                require(expected.status() == Status.REENTRANT, "Java guard");
            }
            var nested = SearchQuery.open(new Source(), request("rgn.astar"));
            require(nested.query().isEmpty() && nested.report().status() == Status.REENTRANT,
                    "native enclosing guard");
            var legacy =
                SearchRegistry.create(new SearchRegistry.Limits(1, 128, 1000, 16384, 4096, 1));
            try {
                require(legacy.registry().isEmpty() && legacy.report().status() == Status.REENTRANT,
                        "legacy owner must observe the enclosing JNI call");
            } finally {
                legacy.registry().ifPresent(SearchRegistry::close);
            }
        };
        var failure = new AtomicReference<Throwable>();
        var foreign = new Thread(() -> {
            try {
                try {
                    query.advance(1);
                    throw new AssertionError("foreign query call");
                } catch (WrongThreadException expected) {
                }
                try {
                    query.close();
                    throw new AssertionError("foreign query close");
                } catch (WrongThreadException expected) {
                }
            } catch (Throwable error) {
                failure.set(error);
            }
        });
        foreign.start();
        foreign.join(5000);
        require(!foreign.isAlive() && failure.get() == null && source.evaluations == 0,
                "thread confinement before callbacks");
        require(finish(query).phase() == SearchQuery.Phase.FOUND, "owner still progresses");
        try {
            source.captured.remainingWork();
            throw new AssertionError("expired context");
        } catch (IllegalStateException expected) {
        }
        try {
            source.sink.offer(new SearchSpace.Transition(0, 0, 0, 0));
            throw new AssertionError("expired sink");
        } catch (IllegalStateException expected) {
        }
        try {
            source.scratch.get(ValueLayout.JAVA_LONG, 0);
            throw new AssertionError("expired scratch segment");
        } catch (IllegalStateException expected) {
        }
        query.close();
        try {
            query.read();
            throw new AssertionError("closed query read");
        } catch (IllegalStateException expected) {
        }
        var changing = new Source();
        try (var repair = open(changing, request("rgn.dijkstra"))) {
            require(repair.advance(1).phase() == SearchQuery.Phase.IN_PROGRESS,
                    "first bounded slice");
            ++changing.version;
            require(finish(repair).phase() == SearchQuery.Phase.STALE, "explicit revision fence");
        }
        try (var cancelled = open(new Source(), request("rgn.astar"))) {
            require(cancelled.cancel().phase() == SearchQuery.Phase.CANCELLED &&
                        cancelled.advance(1).phase() == SearchQuery.Phase.CANCELLED,
                    "terminal cancel");
        }
    }
    private static void publication() {
        long exact;
        try (var query = open(new Source(), request("rgn.astar"))) {
            require(finish(query).phase() == SearchQuery.Phase.FOUND, "baseline before copy");
            exact = query.read().statistics().work();
        }
        for (int mode = 0; mode < 3; ++mode) {
            try (var query = open(new Source(),
                                  request("rgn.astar", mode == 2 ? exact : 100000, 16384, 4096,
                                          mode == 0 ? 2 : 128, mode == 1 ? 0 : 65536))) {
                require(finish(query).phase() == SearchQuery.Phase.FOUND,
                        "found before copy refusal");
                long before = query.read().statistics().work();
                var copied = query.copyPath();
                require(copied.report().status() ==
                                (mode == 2 ? Status.WORK_LIMIT : Status.MEMORY_LIMIT) &&
                            copied.path().isEmpty() && copied.requiredSteps() == 3,
                        "atomic copy refusal");
                if (mode == 0)
                    require(query.read().statistics().work() == before,
                            "Java list cap consumes no copy credit");
            }
        }
        var source = new Source();
        source.chain = 20;
        source.goal = 19;
        try (var query = open(source, request("rgn.astar", 100000, 400, 4096, 128, 65536))) {
            require(finish(query).phase() == SearchQuery.Phase.FOUND, "longer owned output");
            long before = query.read().statistics().work();
            var refused = query.copyPath();
            require(refused.report().status() == Status.MEMORY_LIMIT &&
                        refused.report().phase() == SearchQuery.Phase.FOUND &&
                        refused.requiredSteps() == 20 && refused.path().isEmpty() &&
                        query.read().statistics().work() == before,
                    "wire failure preserves native result and original credits");
        }
    }
    public static void main(String[] args) throws Exception {
        NavigationContext.load(Path.of(args[0]));
        switch (args[1]) {
        case "search" -> search();
        case "contracts" -> contracts();
        case "resources" -> resources();
        case "ownership" -> ownership();
        case "publication" -> publication();
        default -> throw new IllegalArgumentException("Unknown query category: " + args[1]);
        }
        System.out.println("PASS public search query " + args[1]);
    }
}

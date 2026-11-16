// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.WrongThreadException;
import java.nio.file.Path;
import java.util.List;
import java.util.concurrent.atomic.AtomicReference;
import java.util.function.BiConsumer;
import java.util.function.BiFunction;
import rgn.internal.ffm.RgnSearchDelegationLimits;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.SearchSpace;
import rgn.support.Revision;
import rgn.support.Status;

/** Host composition only: every path and ranking is computed by the C++ solver. */
public final class SearchDelegationContract {
    private SearchDelegationContract() {}
    private static void require(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }
    private static final class Source implements SearchSpace {
        long version = 1;
        int chain, evaluations, expansions;
        boolean empty, partial;
        Runnable onEvaluate;
        public Revision revision() { return new Revision(71, version); }
        public Evaluation evaluate(long state, Context context) {
            ++evaluations;
            if (onEvaluate != null) onEvaluate.run();
            return new Evaluation(Availability.READY, state == (chain == 0 ? 1 : chain - 1), 0);
        }
        public Availability expand(long state, Sink sink, Context context) {
            ++expansions;
            if (!empty) {
                if (chain > 0) {
                    if (state < chain - 1) sink.offer(new Transition(state + 1, state + 100, 1, 0));
                } else if (state == 0) {
                    if (sink.offer(new Transition(1, -17, 5, 0)))
                        sink.offer(new Transition(2, Long.MIN_VALUE, 1, 0));
                } else if (state == 2) sink.offer(new Transition(1, 201, 1, 0));
            }
            return Availability.READY;
        }
        public Availability exhaustion() { return partial ? Availability.MISSING_DATA : Availability.READY; }
    }
    static final class Factory implements SearchAlgorithm {
        String key = "rgn.astar";
        boolean late, eager;
        long maximum = -1;
        int created, advanced, copied, closed;
        Context initial, current;
        Delegate latest;
        RuntimeException advanceError, closeError;
        BiConsumer<Context, Delegate> onAdvance;
        BiFunction<Context, PathSink, Status> onCopy;
        public State create(Input input, Context context) {
            ++created;
            initial = context;
            var failure = advanceError;
            var retirement = closeError;
            var child = late ? null : context.delegate(key, input.limits());
            latest = child;
            if (eager && child != null) child.advance(context, 2);
            return new State() {
                private Delegate view = child;
                public Snapshot report() {
                    return view == null ? new Snapshot(input.revision(), SearchQuery.Phase.IN_PROGRESS, 0, 0, 0, 0, 0)
                                        : view.snapshot();
                }
                public Snapshot advance(Context callback, long slice) {
                    current = callback;
                    ++advanced;
                    if (view == null) latest = view = callback.delegate(key, input.limits());
                    if (onAdvance != null) onAdvance.accept(callback, view);
                    if (failure != null) throw failure;
                    return view.advance(callback, maximum < 0 ? slice : maximum);
                }
                public Status copy(Context callback, PathSink output) {
                    current = callback;
                    ++copied;
                    return onCopy == null ? view.copy(callback, output) : onCopy.apply(callback, output);
                }
                public Status cancel() { return Status.READY; }
                public void close() { ++closed; if (retirement != null) throw retirement; }
            };
        }
    }
    private static SearchRegistry registry(long children, long depth, long keyBytes, int slots, long callback) {
        var build = SearchRegistry.create(new SearchRegistry.Limits(4, 256, 10000, 8192, callback, slots),
            new SearchRegistry.DelegationLimits(children, depth, keyBytes));
        require(build.report().status() == Status.READY, "explicit delegated registry");
        return build.registry().orElseThrow();
    }
    private static SearchQuery.Request request(long work) {
        return new SearchQuery.Request("host.outer", 0, work, new SearchQuery.Limits(128, 256, 1 << 20),
            128, 65536, new SearchQuery.TransportLimits(16384, 8192, 128));
    }
    private static SearchQuery open(SearchRegistry registry, Source source) {
        return open(registry, source, 100000);
    }
    private static SearchQuery open(SearchRegistry registry, Source source, long work) {
        var build = registry.open(source, request(work));
        require(build.report().status() == Status.READY, "native query owner published");
        return build.query().orElseThrow();
    }
    private static SearchQuery.Report finish(SearchQuery query) {
        var report = query.read();
        for (int step = 0; step < 128 && report.phase() == SearchQuery.Phase.IN_PROGRESS; ++step)
            report = query.advance(1);
        require(report.phase() != SearchQuery.Phase.IN_PROGRESS, "bounded host fixture terminates");
        return report;
    }
    private static void expect(Status status, Runnable action) {
        try { action.run(); throw new AssertionError("Expected " + status); }
        catch (SearchException error) { require(error.status() == status, "search refusal " + error); }
    }
    private static void composition() {
        require(RgnSearchDelegationLimits.sizeof() == 24, "generated x64 delegation layout");
        for (var builtin : List.of("rgn.astar", "rgn.dijkstra")) {
            var outer = new Factory();
            var inner = new Factory();
            outer.key = "host.inner";
            inner.key = builtin;
            try (var registry = registry(2, 2, 128, 4, 65536)) {
                registry.add("host.outer", outer);
                registry.add("host.inner", inner);
                var source = new Source();
                try (var query = open(registry, source)) {
                    var report = finish(query);
                    require(report.phase() == SearchQuery.Phase.FOUND && report.cost() == 2 &&
                                report.statistics().expansions() == 2 && source.expansions == 2,
                            "nested factories use the real native exact solver on all edges");
                    var copy = query.copyPath();
                    require(copy.report().status() == Status.READY && copy.path().size() == 3 &&
                                copy.path().get(1).state() == 2 && copy.path().get(1).action().orElseThrow() == Long.MIN_VALUE &&
                                copy.path().get(2).action().orElseThrow() == 201,
                            "native IDs/actions/costs cross generated delegation functions");
                    expect(Status.AUTHORITY_UNRESOLVED, registry::close);
                }
                require(outer.created == 1 && inner.created == 1 && outer.closed == 1 && inner.closed == 1 &&
                            registry.inspect().liveJavaQueries() == 0, "both VM states retire once");
                for (boolean flying : new boolean[] {false, true}) {
                    var host = new NavigationContextContract.Host();
                    try (var context = NavigationContextContract.selectedContext(flying, host,
                             new NavigationContext.Limits(0, 0, 1, 65536, 10000000, 1024, 8192), registry);
                         var request = SearchContextContract.request(context, host, flying, "host.outer");
                         var plan = request.open(new Revision(22, 1), 10000000)) {
                        NavigationContextContract.ready(plan);
                        NavigationContextContract.drive(plan.admit(new Revision(45, 1)),
                            new ExecutionDriver(42, new Revision(7, 1), NavigationContextContract.initial(flying)));
                    }
                }
                SourceCompositionContract.selectedRegistryJourneys(registry, "host.outer");
                require(outer.created == outer.closed && inner.created == inner.closed &&
                            outer.copied > 0 && inner.copied > 0 && registry.inspect().liveJavaQueries() == 0,
                        "Ground/Volume/mixed reach physical commands and receipts through nested host factories");
            }
        }
    }
    private static void contracts() {
        for (boolean partial : new boolean[] {false, true}) {
            var source = new Source();
            source.empty = true;
            source.partial = partial;
            var factory = new Factory();
            try (var registry = registry(1, 1, 128, 1, 65536)) {
                registry.add("host.outer", factory);
                try (var query = open(registry, source)) {
                    require(finish(query).phase() == (partial ? SearchQuery.Phase.MISSING_DATA : SearchQuery.Phase.NO_PATH),
                            "delegation preserves source completeness");
                }
            }
        }
        var outer = new Factory();
        var inner = new Factory();
        outer.key = "host.inner";
        outer.late = true;
        var error = new IllegalStateException("late nested state failed");
        inner.advanceError = error;
        try (var registry = registry(2, 2, 128, 4, 65536)) {
            registry.add("host.outer", outer);
            registry.add("host.inner", inner);
            try (var failed = open(registry, new Source())) {
                var report = finish(failed);
                require(report.phase() == SearchQuery.Phase.CALLBACK_FAILURE && report.callbackFailure().orElseThrow() == error,
                        "late child creation uses the original root diagnostic");
                inner.advanceError = null;
                try (var fresh = open(registry, new Source())) {
                    require(finish(fresh).phase() == SearchQuery.Phase.FOUND && fresh.callbackFailure().isEmpty(),
                            "another query is not contaminated by the failed child");
                }
            }
        }
        outer.maximum = -1;
        inner.eager = true;
        inner.advanceError = null;
        try (var registry = registry(2, 2, 128, 3, 65536)) {
            registry.add("host.outer", outer);
            registry.add("host.inner", inner);
            var source = new Source();
            try (var query = open(registry, source)) {
                require(finish(query).phase() == SearchQuery.Phase.INVALID_SOURCE && source.expansions == 0,
                        "FFM child initialization inherits the remaining slice before its eager advance");
            }
        }
        var physicalFactory = new Factory();
        try (var registry = registry(1, 1, 128, 1, 65536)) {
            registry.add("host.outer", physicalFactory);
            for (boolean flying : new boolean[] {false, true}) {
                var host = new NavigationContextContract.Host();
                host.validation = Status.COLLISION;
                try (var context = NavigationContextContract.selectedContext(flying, host,
                         new NavigationContext.Limits(0, 0, 1, 65536, 10000000, 1024, 8192), registry);
                     var request = SearchContextContract.request(context, host, flying, "host.outer");
                     var plan = request.open(new Revision(22, 1), 10000000)) {
                    var report = plan.report();
                    for (int tick = 0; tick < 10000 && report.status() == Status.PLANNING; ++tick)
                        report = plan.advance(64);
                    require(report.status() == Status.NO_PATH && plan.phase(0).isEmpty(),
                            "physical collision remains a refusal with a delegated solver");
                }
            }
        }
        var factory = new Factory();
        factory.key = "host.missing";
        try (var registry = registry(1, 1, 128, 1, 65536)) {
            registry.add("host.outer", factory);
            try (var query = open(registry, new Source())) {
                require(finish(query).phase() == SearchQuery.Phase.UNSUPPORTED, "unknown child key has no fallback");
            }
        }
    }
    private static void resources() {
        for (var limits : List.of(new SearchRegistry.DelegationLimits(0, 2, 128),
                                  new SearchRegistry.DelegationLimits(2, 0, 128),
                                  new SearchRegistry.DelegationLimits(2, 2, 1))) {
            var factory = new Factory();
            try (var registry = SearchRegistry.create(new SearchRegistry.Limits(2, 128, 10000, 8192, 65536, 2), limits)
                     .registry().orElseThrow()) {
                registry.add("host.outer", factory);
                try (var query = open(registry, new Source())) {
                    require(finish(query).phase() == SearchQuery.Phase.MEMORY_LIMIT, "native delegation cap retained");
                }
            }
        }
        var outer = new Factory();
        outer.key = "host.inner";
        var inner = new Factory();
        try (var registry = registry(2, 2, 128, 1, 65536)) {
            registry.add("host.outer", outer);
            registry.add("host.inner", inner);
            try (var query = open(registry, new Source())) {
                require(finish(query).phase() == SearchQuery.Phase.MEMORY_LIMIT && inner.created == 0,
                        "nested VM state slots remain shared, distinct from native child count");
            }
            require(registry.inspect().liveJavaQueries() == 0, "partial nested slot is released");
        }
        var factory = new Factory();
        try (var registry = SearchRegistry.create(new SearchRegistry.Limits(2, 128, 10000, 8192, 65536, 2)).registry().orElseThrow()) {
            registry.add("host.outer", factory);
            try (var query = open(registry, new Source())) {
                require(finish(query).phase() == SearchQuery.Phase.MEMORY_LIMIT, "legacy creation does not enable delegation");
            }
        }
        try (var registry = registry(1, 1, 128, 1, 65536)) {
            registry.add("host.outer", factory);
            long work;
            try (var query = open(registry, new Source())) { work = finish(query).statistics().work(); }
            try (var query = open(registry, new Source(), work - 1)) {
                require(finish(query).phase() == SearchQuery.Phase.WORK_LIMIT, "original work grant, no reset in the delegate");
            }
        }
        var chain = new Source();
        chain.chain = 8;
        try (var registry = registry(1, 1, 128, 1, 500)) {
            registry.add("host.outer", factory);
            try (var query = open(registry, chain)) {
                require(finish(query).phase() == SearchQuery.Phase.FOUND, "create/advance fit the callback payload");
                var copy = query.copyPath();
                require(copy.report().phase() == SearchQuery.Phase.MEMORY_LIMIT && copy.path().isEmpty(),
                        "delegated path wire cap refuses atomically before publication");
            }
        }
    }
    private static void ownership() throws Exception {
        var factory = new Factory();
        try (var registry = registry(1, 1, 128, 3, 65536)) {
            registry.add("host.outer", factory);
            SearchAlgorithm.Delegate firstView;
            SearchAlgorithm.Context ended;
            try (var first = open(registry, new Source())) {
                firstView = factory.latest;
                ended = factory.initial;
                try { firstView.read(ended); throw new AssertionError("ended create context"); }
                catch (IllegalStateException expected) {}
                var wrong = new AtomicReference<Throwable>();
                Thread.ofPlatform().start(() -> {
                    try { firstView.snapshot(); } catch (Throwable error) { wrong.set(error); }
                }).join();
                require(wrong.get() instanceof WrongThreadException, "delegated view is thread confined");
                try (var second = open(registry, new Source())) {
                    factory.onAdvance = (context, view) -> {
                        if (view != firstView) {
                            expect(Status.INVALID, () -> firstView.read(context));
                            factory.onAdvance = null;
                        }
                    };
                    require(finish(second).phase() == SearchQuery.Phase.INVALID_SOURCE, "other Entry cannot operate this child");
                    require(finish(first).phase() == SearchQuery.Phase.FOUND, "original query remains functional");
                }
            }
            require(firstView.snapshot().phase() == SearchQuery.Phase.FOUND, "immutable snapshot remains inspectable after retirement");
        }
        var source = new Source();
        var paused = new Factory();
        try (var registry = registry(1, 1, 128, 1, 65536)) {
            registry.add("host.outer", paused);
            source.onEvaluate = () -> expect(Status.INVALID, () -> paused.latest.read(paused.current));
            try (var query = open(registry, source)) {
                require(finish(query).phase() == SearchQuery.Phase.INVALID_SOURCE,
                        "source upcall cannot reuse its paused algorithm context even if refusal is ignored");
            }
        }
    }
    private static void publication() {
        var factory = new Factory();
        try (var registry = registry(1, 1, 128, 1, 65536)) {
            registry.add("host.outer", factory);
            var source = new Source();
            try (var query = open(registry, source)) {
                require(finish(query).phase() == SearchQuery.Phase.FOUND, "prepared before stale copy");
                ++source.version;
                require(query.copyPath().report().phase() == SearchQuery.Phase.STALE, "stale delegated result not published");
            }
            factory.onCopy = (context, output) -> factory.latest.copy(context, new SearchAlgorithm.PathSink() {
                private boolean attempted;
                public long expectedSize() { return output.expectedSize(); }
                public boolean offer(SearchQuery.Step step) {
                    if (!attempted) {
                        attempted = true;
                        require(factory.latest.copy(context, output) == Status.INVALID,
                                "recursive copy refuses through its typed result");
                    }
                    return output.offer(step);
                }
            });
            try (var query = open(registry, new Source())) {
                finish(query);
                var copy = query.copyPath();
                require(copy.report().phase() == SearchQuery.Phase.INVALID_SOURCE && copy.path().isEmpty(),
                        "sink reentry cannot overwrite shared staging or publish a partial path");
            }
            factory.onCopy = null;
            factory.onAdvance = (context, view) -> view.cancel(context);
            try (var query = open(registry, new Source())) {
                require(finish(query).phase() == SearchQuery.Phase.CANCELLED, "explicit child cancellation reaches its parent snapshot");
            }
        }
        var outer = new Factory();
        var inner = new Factory();
        outer.key = "host.inner";
        var retirement = new IllegalStateException("nested retirement failure");
        inner.closeError = retirement;
        try (var registry = registry(2, 2, 128, 2, 65536)) {
            registry.add("host.outer", outer);
            registry.add("host.inner", inner);
            var query = open(registry, new Source());
            finish(query);
            query.close();
            var report = registry.inspect();
            require(report.liveJavaQueries() == 0 && report.javaRetirementFailures() == 1 &&
                        report.nativeRetirementFailures() == 0 && query.callbackFailure().orElseThrow() == retirement,
                    "child retirement contained once and retained on the original query diagnostic");
        }
    }
    public static void main(String[] args) throws Exception {
        NavigationContext.load(Path.of(args[0]));
        switch (args[1]) {
            case "composition" -> composition();
            case "contracts" -> contracts();
            case "resources" -> resources();
            case "ownership" -> ownership();
            case "publication" -> publication();
            default -> throw new IllegalArgumentException("Unknown delegated category: " + args[1]);
        }
        System.out.println("PASS delegated Java search " + args[1]);
    }
}

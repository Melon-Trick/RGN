// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.WrongThreadException;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.file.Path;
import java.util.concurrent.atomic.AtomicReference;
import rgn.IncrementalQueryContract.Graph;
import rgn.internal.runtime.NativeLibrary;
import rgn.navigation.search.IncrementalAlgorithm;
import rgn.navigation.search.IncrementalQuery;
import rgn.navigation.search.IncrementalRegistry;
import rgn.internal.jni.navigation.search.BoundIncrementalRegistry;
import rgn.navigation.search.RevisableSearchGraph;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.SearchSpace;
import rgn.support.Status;

/** Real native delegation through public callbacks, never a Java solver. */
public final class IncrementalRegistryContract {
    private IncrementalRegistryContract() {}
    private static void require(boolean value, String reason) {
        if (!value)
            throw new AssertionError(reason);
    }
    private static final IncrementalAlgorithm.Capabilities capabilities =
        new IncrementalAlgorithm.Capabilities(true, true);
    private static IncrementalAlgorithm.Snapshot snapshot(IncrementalQuery.Report value) {
        var search = value.search();
        var stats = search.statistics();
        return new IncrementalAlgorithm.Snapshot(
            new SearchAlgorithm.Snapshot(search.revision(), search.phase(), search.pathSize(),
                                         search.cost(), stats.states(), stats.queued(),
                                         stats.staleEntries()),
            0, 0, 0);
    }
    private static final class Factory implements IncrementalAlgorithm {
        final String backend;
        int created, retired, advances, mutations, copies, cancellations;
        boolean throwReport, throwAdvance, throwClose, contradict, badCounter, pausedProbe,
            replaceChild;
        int badCopy;
        Context captured;
        SearchAlgorithm.Workspace consumer;
        Delegate alias, foreign;
        MemorySegment workspace, scratch;
        final IllegalStateException error = new IllegalStateException("factory error");
        Factory(String backend) { this.backend = backend; }
        public State create(Input input, Context context) {
            ++created;
            captured = context;
            workspace = context.workspace(16, 8);
            workspace.set(ValueLayout.JAVA_LONG, 0, 73);
            scratch = context.allocate(8, 8);
            require(context.presence(input.request().initial()).present() &&
                        context.estimate(input.request().initial(), input.request().terminal())
                                .value() == 0,
                    "borrowed graph views");
            int[] arcs = {0};
            require(context.arcs(0, RevisableSearchGraph.Adjacency.OUTGOING, (edge, borrowed) -> {
                consumer = borrowed;
                ++arcs[0];
                require(edge.from() == 0, "original outgoing orientation");
                borrowed.workspace(8, 8);
                borrowed.allocate(8, 8);
                borrowed.consume(0);
                if (pausedProbe) {
                    try {
                        context.consume(0);
                        throw new AssertionError("parent was not paused");
                    } catch (SearchException refused) {
                        require(refused.status() == Status.INVALID,
                                "parent suspended during consumer");
                    }
                }
                return true;
            }) == SearchSpace.Availability.READY && arcs[0] == 2, "synchronous complete consumer");
            require(context.arcs(3, RevisableSearchGraph.Adjacency.INCOMING, (edge, borrowed) -> {
                require(edge.target() == 3, "incoming retains original orientation");
                return true;
            }) == SearchSpace.Availability.READY, "incoming source access");
            var first = context.delegate(backend, input.limits());
            if (replaceChild) {
                first.cancel(context);
                require(first.release(context) == Status.READY, "explicit child retirement");
            }
            final var child = replaceChild ? context.delegate(backend, input.limits()) : first;
            alias = child;
            var lease = workspace;
            return new State() {
                public Snapshot report() {
                    if (throwReport)
                        throw error;
                    return snapshot(child.snapshot());
                }
                public Snapshot advance(Context context, long steps) {
                    captured = context;
                    ++advances;
                    require(context.remainingSteps() <= steps, "native shared slice");
                    if (throwAdvance)
                        throw error;
                    if (foreign != null)
                        foreign.read(context);
                    child.read(context);
                    var report = snapshot(child.advance(context, steps));
                    return badCounter ? new Snapshot(report.search(), Long.MAX_VALUE, 0, 0)
                                      : report;
                }
                public Mutation mutate(Context context, Change change) {
                    captured = context;
                    ++mutations;
                    for (long i = 0; i < change.changedStates(); ++i)
                        require(context.changedState(i) <= 3, "borrowed immutable changed IDs");
                    var updated = child.mutate(context);
                    return new Mutation(contradict ? IncrementalQuery.Disposition.REFUSED
                                                   : updated.disposition(),
                                        updated.problem(), snapshot(updated.current()));
                }
                public Status copy(Context context, SearchAlgorithm.PathSink output) {
                    captured = context;
                    ++copies;
                    if (badCopy == 2) {
                        try {
                            child.release(context);
                        } catch (SearchException expected) {
                            require(expected.status() == Status.INVALID,
                                    "release during copy forbidden");
                        }
                    }
                    if (badCopy != 1)
                        return child.copy(context, output);
                    return child.copy(context, new SearchAlgorithm.PathSink() {
                        int index;
                        public long expectedSize() { return output.expectedSize(); }
                        public boolean offer(SearchQuery.Step step) {
                            return output.offer(
                                index++ == 0 ? new SearchQuery.Step(99, step.action(), step.cost())
                                             : step);
                        }
                    });
                }
                public Status cancel() {
                    ++cancellations;
                    return Status.READY;
                }
                public void close() {
                    ++retired;
                    require(lease.get(ValueLayout.JAVA_LONG, 0) == 73,
                            "workspace valid during host retirement");
                    if (throwClose)
                        throw error;
                }
            };
        }
    }
    private static boolean jni;
    private static IncrementalRegistry registry(int strategies, int states, long children,
                                                long depth, long callback) {
        var limits = new SearchRegistry.Limits(strategies, 256, 100000, 32768, callback, states);
        var delegation = new SearchRegistry.DelegationLimits(children, depth, 128);
        var built = jni ? BoundIncrementalRegistry.create(limits, delegation)
                        : IncrementalRegistry.create(limits, delegation);
        if (jni && built.registry().isPresent())
            require(built.registry().orElseThrow() instanceof BoundIncrementalRegistry,
                    "actual JNI repair registry");
        return built.registry().orElseThrow();
    }
    private static IncrementalRegistry registry() { return registry(8, 16, 16, 4, 65536); }
    private static IncrementalQuery query(IncrementalRegistry registry, String key) {
        return registry.open(new Graph(1, false), IncrementalQueryContract.input(key))
            .query()
            .orElseThrow();
    }
    private static void composition() {
        for (String backend : new String[] {"rgn.lpastar", "rgn.dstarlite", "rgn.dstar"}) {
            var factory = new Factory(backend);
            try (var registry = registry()) {
                require(registry.add("host.repair", capabilities, factory).status() == Status.READY,
                        "complete factory registered");
                try (var query = query(registry, "host.repair")) {
                    var solved = IncrementalQueryContract.run(query);
                    require(solved.search().phase() == SearchQuery.Phase.FOUND &&
                                solved.search().cost() == 1,
                            "actual native optimal route: " + solved);
                    try (var changes = IncrementalQueryContract.changes(jni, 1, 2, 0, 1)
                                           .changes()
                                           .orElseThrow()) {
                        require(query.update(new Graph(2, true), changes,
                                             IncrementalQueryContract.request(0, 2), 100000)
                                        .disposition() == IncrementalQuery.Disposition.ACCEPTED,
                                "real native delegated mutation");
                    }
                    require(IncrementalQueryContract.run(query).search().cost() == 4 &&
                                query.copyPath().path().get(1).state() == 2,
                            "repaired path from native child");
                    boolean moving = !backend.equals("rgn.lpastar");
                    require(query.reanchor(IncrementalQueryContract.request(2, 3), 100000)
                                    .disposition() ==
                                (moving ? IncrementalQuery.Disposition.ACCEPTED
                                        : IncrementalQuery.Disposition.REQUIRES_RESTART),
                            "child-specific capability result");
                    IncrementalQueryContract.run(query);
                    require(
                        query.refresh(IncrementalQueryContract.request(moving ? 2 : 0, 4), 100000)
                                .disposition() == IncrementalQuery.Disposition.ACCEPTED,
                        "delegated refresh");
                    require(IncrementalQueryContract.run(query).search().phase() ==
                                SearchQuery.Phase.FOUND,
                            "refresh native completion");
                }
                require(factory.created == 1 && factory.retired == 1 && factory.mutations == 3 &&
                            factory.copies > 0 && registry.inspect().liveJavaQueries() == 0,
                        "full lifecycle once");
            }
        }
        try (var registry = registry()) {
            var inner = new Factory("rgn.dstarlite");
            var outer = new Factory("host.inner");
            registry.add("host.inner", capabilities, inner);
            registry.add("host.outer", capabilities, outer);
            try (var query = query(registry, "host.outer")) {
                require(IncrementalQueryContract.run(query).search().cost() == 1 &&
                            query.copyPath().path().size() == 3,
                        "nested factories share actual native source and grant");
            }
            require(inner.retired == 1 && outer.retired == 1, "nested retirement");
        }
        try (var registry = registry()) {
            var replacement = new Factory("rgn.dstar");
            replacement.replaceChild = true;
            registry.add("host.replace", capabilities, replacement);
            try (var query = query(registry, "host.replace")) {
                require(IncrementalQueryContract.run(query).search().cost() == 1,
                        "cancel/release child then explicit new child");
            }
        }
    }
    private static void contracts() {
        try (var registry = registry()) {
            var factory = new Factory("rgn.dstarlite");
            registry.add("host.fixed", new IncrementalAlgorithm.Capabilities(false, false),
                         factory);
            require(registry.add("host.fixed", capabilities, factory).status() != Status.READY,
                    "no replacement of live key");
            require(registry.open(new Graph(1, false), IncrementalQueryContract.input("absent"))
                        .query()
                        .isEmpty(),
                    "no unknown-key fallback");
            try (var query = query(registry, "host.fixed")) {
                IncrementalQueryContract.run(query);
                int mutations = factory.mutations;
                require(
                    query.reanchor(IncrementalQueryContract.request(2, 2), 100000).disposition() ==
                            IncrementalQuery.Disposition.REQUIRES_RESTART &&
                        query.refresh(IncrementalQueryContract.request(0, 3), 100000)
                                .disposition() == IncrementalQuery.Disposition.REQUIRES_RESTART &&
                        factory.mutations == mutations,
                    "declaration capability checked before invoking factory");
            }
        }
        try (var registry = registry()) {
            var factory = new Factory("rgn.dstarlite");
            factory.throwReport = true;
            registry.add("host.partial", capabilities, factory);
            try (var query = query(registry, "host.partial")) {
                require(IncrementalQueryContract.run(query).search().phase() ==
                            SearchQuery.Phase.CALLBACK_FAILURE,
                        "partial report exception contained");
            }
            require(factory.created == factory.retired && registry.inspect().liveJavaQueries() == 0,
                    "partial state closed once");
        }
        try (var registry = registry()) {
            var factory = new Factory("rgn.dstarlite");
            factory.pausedProbe = true;
            registry.add("host.paused", capabilities, factory);
            try (var query = query(registry, "host.paused")) {
                require(IncrementalQueryContract.run(query).search().phase() !=
                            SearchQuery.Phase.FOUND,
                        "ignored parent reuse in consumer stays latched");
            }
        }
        try (var registry = registry()) {
            var factory = new Factory("rgn.dstarlite");
            factory.badCounter = true;
            registry.add("host.counters", capabilities, factory);
            try (var query = query(registry, "host.counters")) {
                require(IncrementalQueryContract.run(query).search().phase() !=
                            SearchQuery.Phase.FOUND,
                        "claimed own steps cannot exceed original slice");
            }
        }
    }
    private static void resources() {
        try (var registry = registry(1, 1, 16, 4, 65536)) {
            var factory = new Factory("rgn.dstarlite");
            registry.add("host.only", capabilities, factory);
            require(registry.add("host.extra", capabilities, factory).status() ==
                        Status.MEMORY_LIMIT,
                    "entry count cap");
            try (var first = query(registry, "host.only");
                 var second = query(registry, "host.only")) {
                require(IncrementalQueryContract.run(first).search().phase() ==
                                SearchQuery.Phase.FOUND &&
                            IncrementalQueryContract.run(second).search().phase() ==
                                SearchQuery.Phase.MEMORY_LIMIT &&
                            registry.inspect().liveJavaQueries() == 1,
                        "bounded Java state slots do not retire live peer");
            }
        }
        for (long callback : new long[] {128, 65536}) {
            try (var registry = registry(8, 16, callback == 128 ? 16 : 0, 4, callback)) {
                registry.add("host.low", capabilities, new Factory("rgn.dstarlite"));
                try (var query = query(registry, "host.low")) {
                    require(IncrementalQueryContract.run(query).search().phase() ==
                                SearchQuery.Phase.MEMORY_LIMIT,
                            "callback and child creation caps");
                }
            }
        }
        try (var registry = registry()) {
            registry.add("host.exact", capabilities, new Factory("rgn.dstarlite"));
            long exact;
            try (var measured = query(registry, "host.exact")) {
                IncrementalQueryContract.run(measured);
                exact = measured.read().grantWork();
            }
            for (boolean enough : new boolean[] {true, false}) {
                var input = IncrementalQueryContract.input("host.exact", exact - (enough ? 0 : 1),
                                                           16384, 4096, 128, 65536);
                try (var query = registry.open(new Graph(1, false), input).query().orElseThrow()) {
                    require(IncrementalQueryContract.run(query).search().phase() ==
                                (enough ? SearchQuery.Phase.FOUND : SearchQuery.Phase.WORK_LIMIT),
                            "original exact parent/child grant and one less");
                }
            }
        }
    }
    private static void ownership() throws Exception {
        try (var registry = registry()) {
            var factory = new Factory("rgn.dstarlite");
            registry.add("host.live", capabilities, factory);
            try (var query = query(registry, "host.live")) {
                try {
                    registry.close();
                    throw new AssertionError("closed retained registry");
                } catch (SearchException refused) {
                    require(refused.status() == Status.AUTHORITY_UNRESOLVED,
                            "upcalls pinned by session");
                }
                require(IncrementalQueryContract.run(query).search().phase() ==
                            SearchQuery.Phase.FOUND,
                        "still usable");
                try {
                    factory.captured.remainingSteps();
                    throw new AssertionError("expired context");
                } catch (IllegalStateException expected) {
                }
                try {
                    factory.consumer.consume(0);
                    throw new AssertionError("expired consumer");
                } catch (IllegalStateException expected) {
                }
                try {
                    factory.scratch.get(ValueLayout.JAVA_LONG, 0);
                    throw new AssertionError("expired scratch");
                } catch (IllegalStateException expected) {
                }
                require(factory.workspace.get(ValueLayout.JAVA_LONG, 0) == 73,
                        "workspace survives callbacks");
                var error = new AtomicReference<Throwable>();
                var thread = new Thread(() -> {
                    try {
                        try {
                            registry.inspect();
                            throw new AssertionError("foreign registry");
                        } catch (WrongThreadException expected) {
                        }
                        try {
                            factory.alias.snapshot();
                            throw new AssertionError("foreign alias");
                        } catch (WrongThreadException expected) {
                        }
                    } catch (Throwable failure) {
                        error.set(failure);
                    }
                });
                thread.start();
                thread.join();
                if (error.get() != null)
                    throw new AssertionError(error.get());
                require(query.cancel().search().phase() == SearchQuery.Phase.CANCELLED &&
                            factory.cancellations == 1 && query.copyPath().path().isEmpty(),
                        "cancel after Found retires the publication");
                query.cancel();
                require(factory.cancellations == 1, "cancel callback once");
            }
            try {
                factory.workspace.get(ValueLayout.JAVA_LONG, 0);
                throw new AssertionError("retired lease");
            } catch (IllegalStateException expected) {
            }
            try (var pending = query(registry, "host.live")) {
                require(pending.cancel().search().phase() == SearchQuery.Phase.CANCELLED &&
                            factory.cancellations == 2,
                        "pending parent cancel callback");
            }
        }
        try (var registry = registry()) {
            var factory = new Factory("rgn.dstarlite");
            registry.add("host.alias", capabilities, factory);
            try (var first = query(registry, "host.alias")) {
                IncrementalQueryContract.run(first);
                factory.foreign = factory.alias;
                try (var second = query(registry, "host.alias")) {
                    require(IncrementalQueryContract.run(second).search().phase() ==
                                SearchQuery.Phase.INVALID_SOURCE,
                            "foreign-parent alias rejected and latched");
                    require(first.read().search().phase() == SearchQuery.Phase.FOUND,
                            "peer remains intact");
                }
            }
        }
        try (var registry = registry()) {
            var factory = new Factory("rgn.dstarlite");
            registry.add("host.errors", capabilities, factory);
            factory.throwAdvance = true;
            try (var failed = query(registry, "host.errors")) {
                require(IncrementalQueryContract.run(failed).search().phase() ==
                                SearchQuery.Phase.CALLBACK_FAILURE &&
                            failed.callbackFailure().orElseThrow() == factory.error,
                        "per-session callback cause");
            }
            factory.throwAdvance = false;
            try (var clean = query(registry, "host.errors")) {
                require(IncrementalQueryContract.run(clean).search().phase() ==
                                SearchQuery.Phase.FOUND &&
                            clean.callbackFailure().isEmpty(),
                        "peer diagnostics isolated");
            }
        }
    }
    private static void publication() {
        for (int mode = 1; mode <= 2; ++mode) {
            try (var registry = registry()) {
                var factory = new Factory("rgn.dstarlite");
                registry.add("host.copy", capabilities, factory);
                try (var query = query(registry, "host.copy")) {
                    IncrementalQueryContract.run(query);
                    factory.badCopy = mode;
                    var copied = query.copyPath();
                    require(copied.path().isEmpty() &&
                                copied.report().search().status() != Status.READY,
                            "malformed/forbidden custom copy is atomic");
                }
            }
        }
        try (var registry = registry()) {
            var factory = new Factory("rgn.dstarlite");
            registry.add("host.contradiction", capabilities, factory);
            try (var query = query(registry, "host.contradiction");
                 var changes =
                     IncrementalQueryContract.changes(jni, 1, 2, 0, 1).changes().orElseThrow()) {
                IncrementalQueryContract.run(query);
                factory.contradict = true;
                var updated = query.update(new Graph(2, true), changes,
                                           IncrementalQueryContract.request(0, 2), 100000);
                require(
                    updated.disposition() == IncrementalQuery.Disposition.ACCEPTED &&
                        updated.current().episode() == 2 &&
                        updated.current().search().phase() == SearchQuery.Phase.CALLBACK_FAILURE &&
                        query.copyPath().path().isEmpty(),
                    "irreversible child adoption plus parent refusal never restores old publication");
                int calls = factory.advances;
                IncrementalQueryContract.run(query);
                require(factory.advances == calls, "no hidden retry");
            }
        }
        try (var registry = registry()) {
            var factory = new Factory("rgn.dstarlite");
            factory.throwClose = true;
            registry.add("host.retire", capabilities, factory);
            var query = query(registry, "host.retire");
            IncrementalQueryContract.run(query);
            query.close();
            var report = registry.inspect();
            require(report.javaRetirementFailures() == 1 &&
                        report.nativeRetirementFailures() == 1 && factory.retired == 1 &&
                        query.callbackFailure().orElseThrow() == factory.error &&
                        registry.retirementFailure().orElseThrow() == factory.error,
                    "retirement failure contained/counted once, inspectable after query close");
        }
    }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        jni = args.length == 3 && args[2].equals("jni");
        switch (args[1]) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "resources" -> resources();
        case "ownership" -> ownership();
        case "publication" -> publication();
        default ->
            throw new IllegalArgumentException("Unknown incremental registry category: " + args[1]);
        }
        System.out.println("PASS incremental public registry " + args[1]);
    }
}

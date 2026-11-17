// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.file.Path;
import java.util.List;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.runtime.NativeLibrary;
import rgn.internal.jni.navigation.search.NativeRegistries;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.internal.jni.navigation.search.NativeChanges;
import rgn.internal.jni.navigation.search.RawValues;
import rgn.navigation.search.SearchSpace;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.RevisableSearchGraph;
import rgn.navigation.search.IncrementalQuery;
import rgn.navigation.search.IncrementalAlgorithm;
import rgn.support.Revision;
import rgn.support.Status;
public final class JniRawQueryContract {
    private static final long BYTES = 1 << 20, WORK = 1000000, MID = Long.MIN_VALUE + 15, GOAL = -1,
                              ACTION = Long.MIN_VALUE + 71;
    private static final SearchQuery.Limits STATIC = new SearchQuery.Limits(64, 256, BYTES);
    private static final IncrementalQuery.Limits INCREMENTAL =
        new IncrementalQuery.Limits(64, 256, BYTES, BYTES, 16);
    private static RawValues.Limits limits() {
        return new RawValues.Limits(WORK, 128, BYTES, BYTES, BYTES, BYTES, 64);
    }
    private static IncrementalQuery.Request request(long from, int revision) {
        return new IncrementalQuery.Request(from, GOAL, new Revision(17, revision));
    }
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static void expect(Class<? extends Throwable> type, Runnable action) {
        try {
            action.run();
        } catch (Throwable error) {
            if (type.isInstance(error))
                return;
            throw error;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    private static NativeRegistries root() {
        return NativeRegistries.integrated(BYTES).registries().orElseThrow();
    }
    static final class World implements SearchSpace, RevisableSearchGraph {
        Revision version;
        final boolean blocked;
        int metadata, calls, emissions;
        boolean probe, overdraw, oversized, invalidArc, nullEvaluation;
        SearchSpace.Context saved;
        MemorySegment scratch;
        SearchSpace.Sink savedSink;
        RuntimeException error;
        String fail = "";
        Availability availability = Availability.READY;
        World(int version, boolean blocked) {
            this.version = new Revision(900, version);
            this.blocked = blocked;
        }
        private void enter(String method, SearchSpace.Context context) {
            ++calls;
            saved = context;
            if (fail.equals(method))
                throw error;
            if (overdraw)
                context.consume(context.remainingWork() + 1);
            if (oversized)
                try {
                    context.allocate(BYTES * 2, 8);
                } catch (IllegalStateException ignored) {
                }
            if (probe) {
                scratch = context.allocate(16, 8);
                scratch.set(ValueLayout.JAVA_LONG, 0, 91);
            }
        }
        public Revision revision() {
            ++metadata;
            if (fail.equals("revision"))
                throw error;
            return version;
        }
        public Availability exhaustion() {
            if (fail.equals("exhaustion"))
                throw error;
            return availability;
        }
        public Evaluation evaluate(long state, SearchSpace.Context context) {
            enter("evaluate", context);
            return nullEvaluation ? null : new Evaluation(Availability.READY, state == GOAL, 0);
        }
        public Availability expand(long state, SearchSpace.Sink sink, SearchSpace.Context context) {
            enter("expand", context);
            savedSink = sink;
            if (state == 0) {
                ++emissions;
                if (!sink.offer(new Transition(MID, ACTION, 1, 0)))
                    return Availability.READY;
            }
            if (state == MID && !blocked) {
                ++emissions;
                sink.offer(new Transition(GOAL, ACTION + 1, 2, 0));
            }
            return Availability.READY;
        }
        public Presence presence(long state, SearchSpace.Context context) {
            enter("presence", context);
            if (overdraw || oversized)
                return null;
            return new Presence(Availability.READY, state == 0 || state == MID || state == GOAL);
        }
        public Bound estimate(long from, long to, SearchSpace.Context context) {
            enter("estimate", context);
            return new Bound(Availability.READY, 0);
        }
        public Availability arcs(long state, Adjacency direction, RevisableSearchGraph.Sink sink,
                                 SearchSpace.Context context) {
            enter("arcs", context);
            var edges = blocked ? List.of(new Arc(0, MID, ACTION, 1, 0))
                                : List.of(new Arc(0, MID, ACTION, 1, 0),
                                          new Arc(MID, GOAL, ACTION + 1, 2, 0));
            for (var edge : edges)
                if (direction == Adjacency.OUTGOING ? edge.from() == state
                                                    : edge.target() == state) {
                    ++emissions;
                    if (!sink.offer(invalidArc ? new Arc(GOAL, 0, ACTION, 1, 0) : edge))
                        break;
                }
            return Availability.READY;
        }
    }
    private static RawValues.StaticReport finishStatic(NativeRawQuery query) {
        var report = query.readStatic();
        for (int n = 0; n < 16 && report.search().status() == SearchQuery.Phase.IN_PROGRESS; ++n)
            report = query.advanceStatic(32);
        return report;
    }
    private static RawValues.IncrementalReport finishIncremental(NativeRawQuery query) {
        var report = query.readIncremental();
        for (int n = 0;
             n < 16 && report.search().search().status() == SearchQuery.Phase.IN_PROGRESS; ++n)
            report = query.advanceIncremental(32);
        return report;
    }
    private static NativeRawQuery stat(NativeRegistries root, World world, String key,
                                       RawValues.Limits limits) {
        var built = NativeRawQuery.openStatic(root, world, key, 0, STATIC, limits);
        return built.query().orElseThrow(() -> new AssertionError("open static " + built));
    }
    private static NativeRawQuery inc(NativeRegistries root, World world, String key) {
        var built =
            NativeRawQuery.openIncremental(root, world, key, request(0, 1), INCREMENTAL, limits());
        return built.query().orElseThrow(() -> new AssertionError("open incremental " + built));
    }
    private static void composition() {
        try (var root = root()) {
            for (String key : List.of("rgn.astar", "rgn.dijkstra"))
                try (var query = stat(root, new World(1, false), key, limits())) {
                    var report = finishStatic(query);
                    require(report.search().status() == SearchQuery.Phase.FOUND &&
                                report.search().cost() == 3,
                            "real static native solution " + report);
                    var path = query.copyStatic();
                    require(path.report().status() == Status.READY && path.path().size() == 3 &&
                                path.path().get(1).state() == MID &&
                                path.path().getFirst().action().isEmpty() &&
                                path.path().get(1).action().orElseThrow() == ACTION,
                            "full static copy / uint64 IDs and actions");
                    long used = path.report().metrics().grantWork();
                    require(query.readStatic().metrics().grantWork() == used,
                            "read never renews/copies credits");
                    expect(IllegalStateException.class, query::readIncremental);
                }
            for (String key : List.of("rgn.lpastar", "rgn.dstarlite", "rgn.dstar"))
                try (var query = inc(root, new World(1, false), key)) {
                    var report = finishIncremental(query);
                    require(report.search().search().status() == SearchQuery.Phase.FOUND &&
                                report.search().search().cost() == 3,
                            "real incremental native solution " + report);
                    var path = query.copyIncremental();
                    require(path.report().status() == Status.READY && path.path().size() == 3 &&
                                path.path().getLast().cost() == 3,
                            "complete incremental copy");
                }
            var unknown = new World(1, false);
            var refused = NativeRawQuery.openStatic(root, unknown, "absent", 0, STATIC, limits());
            require(refused.query().isEmpty() && refused.report().status() == Status.UNSUPPORTED &&
                        unknown.calls == 0,
                    "unknown strategy never falls back");
        }
    }
    private static void ownership() throws Exception {
        var world = new World(1, false);
        world.probe = true;
        var root = root();
        var query = stat(root, world, "rgn.astar", limits());
        root.close();
        require(finishStatic(query).search().status() == SearchQuery.Phase.FOUND,
                "captured registry after close");
        expect(IllegalStateException.class, () -> world.saved.remainingWork());
        expect(IllegalStateException.class, () -> world.scratch.get(ValueLayout.JAVA_LONG, 0));
        expect(IllegalStateException.class,
               () -> world.savedSink.offer(new SearchSpace.Transition(GOAL, ACTION, 1, 0)));
        var failure = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try {
                    query.readStatic();
                } catch (Throwable error) {
                    failure.set(error);
                }
            })
            .join();
        require(failure.get() instanceof WrongThreadException, "foreign query thread refused");
        query.close();
        query.close();
        expect(IllegalStateException.class, query::readStatic);
        var virtualFailure = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try (var owner = root();
                     var q = stat(owner, new World(1, false), "rgn.dijkstra", limits())) {
                    Thread.sleep(1);
                    require(finishStatic(q).search().status() == SearchQuery.Phase.FOUND,
                            "virtual owner");
                } catch (Throwable error) {
                    virtualFailure.set(error);
                }
            })
            .join();
        require(virtualFailure.get() == null,
                "virtual owner survives carrier switch: " + virtualFailure.get());
    }
    private static void resources() {
        try (var root = root()) {
            for (int kind = 0; kind < 5; ++kind) {
                var world = new World(1, false);
                world.overdraw = kind == 3;
                world.oversized = kind == 4;
                world.nullEvaluation = world.overdraw || world.oversized;
                var cap =
                    new RawValues.Limits(kind == 0 ? 0 : WORK, 128, BYTES, kind == 1 ? 0 : BYTES,
                                         kind == 2 ? 0 : BYTES, BYTES, 64);
                var built = NativeRawQuery.openStatic(root, world, "rgn.astar", 0, STATIC, cap);
                var report = built.report();
                if (built.query().isPresent())
                    try (var query = built.query().orElseThrow()) {
                        report = finishStatic(query);
                    }
                require(report.status() == (kind == 0 || kind == 3 ? Status.WORK_LIMIT
                                                                   : Status.MEMORY_LIMIT) &&
                            report.failure().isEmpty(),
                        "bounded resource " + kind + report);
            }
            for (boolean scratch : List.of(false, true)) {
                var world = new World(1, false);
                world.oversized = scratch;
                world.overdraw = !scratch;
                var built = NativeRawQuery.openIncremental(root, world, "rgn.lpastar",
                                                           request(0, 1), INCREMENTAL, limits());
                try (var query = built.query().orElse(null)) {
                    var report = query == null ? built.report() : finishIncremental(query);
                    require(report.status() ==
                                    (scratch ? Status.MEMORY_LIMIT : Status.WORK_LIMIT) &&
                                report.failure().isEmpty(),
                            "bounded graph presence: " + report);
                }
            }
            for (boolean bytes : List.of(false, true)) {
                var cap = new RawValues.Limits(WORK, 128, bytes ? 0 : BYTES, BYTES, BYTES, BYTES,
                                               bytes ? 64 : 0);
                try (var query = stat(root, new World(1, false), "rgn.astar", cap)) {
                    finishStatic(query);
                    var copy = query.copyStatic();
                    require(copy.report().status() == Status.MEMORY_LIMIT &&
                                copy.path().isEmpty() && copy.requiredSteps() == 3,
                            "output refused without partial list");
                }
            }
            var partial = new World(1, true);
            partial.availability = SearchSpace.Availability.MISSING_DATA;
            try (var query = stat(root, partial, "rgn.astar", limits())) {
                require(finishStatic(query).search().status() == SearchQuery.Phase.MISSING_DATA,
                        "incomplete source cannot claim no path");
            }
            try (var query = inc(root, partial, "rgn.lpastar")) {
                require(finishIncremental(query).search().search().status() ==
                            SearchQuery.Phase.MISSING_DATA,
                        "incomplete graph cannot claim no path");
            }
        }
    }
    private static void failures() {
        for (String method : List.of("revision", "evaluate", "expand", "exhaustion")) {
            var world = new World(1, method.equals("exhaustion"));
            var primary = new IllegalStateException("host " + method);
            world.error = primary;
            world.fail = method;
            try (var root = root()) {
                var built =
                    NativeRawQuery.openStatic(root, world, "rgn.astar", 0, STATIC, limits());
                var report = built.report();
                if (built.query().isPresent()) {
                    var query = built.query().orElseThrow();
                    report = finishStatic(query);
                    require(query.copyStatic().path().isEmpty(), "failed query cannot copy");
                    query.close();
                    require(query.callbackFailure().orElseThrow() == primary,
                            "first cause after close");
                }
                require(report.failure().orElseThrow() == primary &&
                            report.status() == Status.CALLBACK_FAILURE,
                        "original host cause " + method + report);
            }
        }
        try (var root = root()) {
            var world = new World(1, false);
            world.nullEvaluation = true;
            try (var query = stat(root, world, "rgn.astar", limits())) {
                var report = finishStatic(query);
                require(report.status() == Status.CALLBACK_FAILURE &&
                            report.failure().orElseThrow() instanceof NullPointerException &&
                            query.copyStatic().path().isEmpty(),
                        "null callback fails at actual evaluation, without path publication");
            }
            var malformed = new World(1, false);
            malformed.invalidArc = true;
            var opened = NativeRawQuery.openIncremental(root, malformed, "rgn.lpastar",
                                                        request(0, 1), INCREMENTAL, limits());
            if (opened.query().isPresent())
                try (var query = opened.query().orElseThrow()) {
                    require(finishIncremental(query).search().search().status() ==
                                SearchQuery.Phase.INVALID_SOURCE,
                            "original arc orientation enforced");
                }
            else
                require(opened.report().search().search().status() ==
                            SearchQuery.Phase.INVALID_SOURCE,
                        "malformed graph refused");
        }
    }
    private static void mutations() {
        try (var root = root()) {
            var c = NativeRawQuery.controls();
            long base = c.peerBytes() + c.graphBytes() + c.grantBytes();
            var exact = new RawValues.Limits(WORK, 128, BYTES, BYTES, BYTES, base, 64);
            try (var query = NativeRawQuery
                                 .openIncremental(root, new World(1, false), "rgn.lpastar",
                                                  request(0, 1), INCREMENTAL, exact)
                                 .query()
                                 .orElseThrow()) {
                finishIncremental(query);
                var before = query.readIncremental();
                var refused = query.refresh(request(0, 2), WORK);
                require(refused.status() == Status.MEMORY_LIMIT &&
                            refused.disposition() == IncrementalQuery.Disposition.REFUSED &&
                            refused.work() == 0 &&
                            query.readIncremental().search().episode() == before.search().episode(),
                        "candidate grant control preflight preserves old episode");
            }
            try (var query = inc(root, new World(1, false), "rgn.lpastar");
                 var changes = NativeChanges
                                   .create(new Revision(900, 1), new Revision(900, 2),
                                           new long[] {0, MID, GOAL},
                                           new NativeChanges.Limits(16, BYTES, BYTES, WORK, BYTES))
                                   .changes()
                                   .orElseThrow()) {
                finishIncremental(query);
                long used = query.readIncremental().metrics().grantWork();
                var closed = changes.share(BYTES).changes().orElseThrow();
                closed.close();
                expect(IllegalStateException.class,
                       () -> query.update(new World(2, true), closed, request(0, 2), WORK));
                require(query.readIncremental().search().search().status() ==
                                SearchQuery.Phase.FOUND &&
                            query.readIncremental().metrics().grantWork() == used,
                        "closed batch refuses before solver entry without poisoning old state");
                var broken = new World(2, true);
                var primary = new IllegalStateException("candidate metadata");
                broken.fail = "revision";
                broken.error = primary;
                var refused = query.update(broken, changes, request(0, 2), WORK);
                require(refused.disposition() != IncrementalQuery.Disposition.ACCEPTED &&
                            refused.status() == Status.CALLBACK_FAILURE &&
                            refused.current().failure().orElseThrow() == primary &&
                            refused.current().search().graph().equals(new Revision(900, 1)) &&
                            refused.current().search().search().status() == SearchQuery.Phase.FOUND,
                        "pre-adoption callback refusal keeps old data and first cause");
                require(query.readIncremental().metrics().grantWork() == used &&
                            query.copyIncremental().path().size() == 3,
                        "old immutable result remains inspectable under old grant");
                var adopted = query.update(new World(2, true), changes, request(0, 2), WORK);
                require(adopted.disposition() == IncrementalQuery.Disposition.ACCEPTED &&
                            finishIncremental(query).search().search().status() ==
                                SearchQuery.Phase.NO_PATH,
                        "explicit corrected candidate can be adopted without a hidden restart");
            }
        }
        for (String key : List.of("rgn.lpastar", "rgn.dstarlite", "rgn.dstar"))
            try (var root = root(); var query = inc(root, new World(1, false), key)) {
                require(finishIncremental(query).search().search().status() ==
                            SearchQuery.Phase.FOUND,
                        "initial repair solution");
                long used = query.readIncremental().search().totalWork();
                for (int version = 2; version <= 3; ++version) {
                    try (var original =
                             NativeChanges
                                 .create(new Revision(900, version - 1), new Revision(900, version),
                                         new long[] {0, MID, GOAL},
                                         new NativeChanges.Limits(16, BYTES, BYTES, WORK, BYTES))
                                 .changes()
                                 .orElseThrow();
                         var shared = original.share(BYTES).changes().orElseThrow()) {
                        original.close();
                        var update = query.update(new World(version, version == 2), shared,
                                                  request(0, version), WORK);
                        require(update.disposition() == IncrementalQuery.Disposition.ACCEPTED,
                                "adopted graph update " + update);
                        require(finishIncremental(query).search().search().status() ==
                                    (version == 2 ? SearchQuery.Phase.NO_PATH
                                                  : SearchQuery.Phase.FOUND),
                                "changed graph result");
                    }
                }
                require(query.readIncremental().search().totalWork() > used,
                        "total work not reset by new explicit episodes");
                var anchor = query.reanchor(request(MID, 4), WORK);
                if (key.equals("rgn.lpastar"))
                    require(anchor.disposition() == IncrementalQuery.Disposition.REQUIRES_RESTART,
                            "LPA cannot move start");
                else {
                    require(anchor.disposition() == IncrementalQuery.Disposition.ACCEPTED,
                            "moving start");
                    finishIncremental(query);
                    require(query.copyIncremental().path().getFirst().state() == MID,
                            "reanchored native path");
                }
                long start = key.equals("rgn.lpastar") ? 0 : MID;
                require(query.refresh(request(start, 5), WORK).disposition() ==
                            IncrementalQuery.Disposition.ACCEPTED,
                        "same-anchor explicit refresh");
                require(finishIncremental(query).search().search().status() ==
                            SearchQuery.Phase.FOUND,
                        "refreshed native solution");
            }
        var staticProxy = new JniSearchFactoriesContract.Proxy("rgn.astar");
        var incrementalProxy = new JniIncrementalFactoriesContract.Proxy("rgn.lpastar");
        try (var root = NativeRegistries
                            .custom(new SearchRegistry.Limits(8, 4096, WORK, BYTES, BYTES, 8),
                                    new SearchRegistry.DelegationLimits(16, 4, 128), BYTES)
                            .registries()
                            .orElseThrow()) {
            root.add("host.static", staticProxy);
            root.addIncremental("host.inc", incrementalProxy,
                                new IncrementalAlgorithm.Capabilities(true, true));
            try (var a = stat(root, new World(1, false), "host.static", limits());
                 var b = inc(root, new World(1, false), "host.inc")) {
                require(finishStatic(a).search().status() == SearchQuery.Phase.FOUND &&
                            finishIncremental(b).search().search().status() ==
                                SearchQuery.Phase.FOUND,
                        "same custom registry and actual native delegates");
                require(root.liveJavaQueries() == 2, "common slot accounting");
                incrementalProxy.contradict = true;
                try (var changes =
                         NativeChanges
                             .create(new Revision(900, 1), new Revision(900, 2),
                                     new long[] {0, MID, GOAL},
                                     new NativeChanges.Limits(16, BYTES, BYTES, WORK, BYTES))
                             .changes()
                             .orElseThrow()) {
                    var result = b.update(new World(2, true), changes, request(0, 2), WORK);
                    require(result.disposition() == IncrementalQuery.Disposition.ACCEPTED &&
                                result.problem() == SearchQuery.Phase.CALLBACK_FAILURE &&
                                b.copyIncremental().path().isEmpty(),
                            "irreversible custom adoption cannot publish old path");
                }
            }
            require(root.liveJavaQueries() == 0 && staticProxy.closes == 1 &&
                        incrementalProxy.closes == 1,
                    "both families retire once");
        }
    }
    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NativeLibrary.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "composition" -> composition();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "failures" -> failures();
        case "mutations" -> mutations();
        default -> throw new IllegalArgumentException("Unknown category");
        }
        System.out.println("JNI raw queries " + category + ": passed");
    }
}

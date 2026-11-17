// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.file.Path;
import java.util.List;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.jni.navigation.search.NativeChanges;
import rgn.internal.jni.navigation.search.NativeRegistries;
import rgn.internal.jni.navigation.session.NativeSession;
import rgn.internal.runtime.NativeLibrary;
import rgn.navigation.search.IncrementalAlgorithm;
import rgn.navigation.search.IncrementalQuery;
import rgn.navigation.search.RevisableSearchGraph;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.SearchSpace;
import rgn.support.Revision;
import rgn.support.Status;

/** Native custom registry -> delegated native repair -> physical session, no Java solver. */
public final class JniIncrementalFactoriesContract {
    private static final long BYTES = 1 << 20, WORK = 1000000, MID = Long.MIN_VALUE + 15, GOAL = -1,
                              ACTION = Long.MIN_VALUE + 71;
    private static final String KEY = "host.incremental";
    private static final IncrementalAlgorithm.Capabilities CAPS =
        new IncrementalAlgorithm.Capabilities(true, true);
    private static final SearchRegistry.DelegationLimits CHILDREN =
        new SearchRegistry.DelegationLimits(16, 4, 128);
    private static final NativeSession.MutationLimits MUTATE =
        new NativeSession.MutationLimits(WORK, BYTES);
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
    private static NativeRegistries root(long callbacks, int slots,
                                         SearchRegistry.DelegationLimits children) {
        var built = NativeRegistries.custom(
            new SearchRegistry.Limits(8, 4096, WORK, BYTES, callbacks, slots), children, BYTES);
        require(built.status() == Status.READY, "registry " + built);
        return built.registries().orElseThrow();
    }
    private static NativeRegistries root() { return root(BYTES, 8, CHILDREN); }
    private static IncrementalAlgorithm.Snapshot snapshot(IncrementalQuery.Report report) {
        var s = report.search();
        var stats = s.statistics();
        return new IncrementalAlgorithm.Snapshot(
            new SearchAlgorithm.Snapshot(s.revision(), s.phase(), s.pathSize(), s.cost(),
                                         stats.states(), stats.queued(), stats.staleEntries()),
            0, 0, 0);
    }
    static final class Proxy implements IncrementalAlgorithm {
        final String key;
        int creates, reports, advances, mutations, copies, closes;
        boolean probe, overdraw, oversized, contradict, invalidChange, refuse, copyRelease,
            releaseChild, nullState, nullReport;
        RuntimeException createError, reportError, advanceError, mutationError, copyError,
            closeError;
        Context saved;
        SearchAlgorithm.Workspace workspaceView;
        MemorySegment memory, scratch;
        Operation lastOperation;
        Proxy(String key) { this.key = key; }
        @Override
        public State create(Input input, Context context) {
            ++creates;
            saved = context;
            if (createError != null)
                throw createError;
            if (probe) {
                memory = context.workspace(32, 8);
                memory.set(ValueLayout.JAVA_LONG, 0, 91);
                scratch = context.allocate(24, 8);
                require(context.presence(input.request().initial()).present(),
                        "actual initial presence");
                require(context.estimate(input.request().initial(), input.request().initial())
                                .value() == 0,
                        "native same-state bound");
                require(
                    context.arcs(input.request().initial(), RevisableSearchGraph.Adjacency.OUTGOING,
                                 (arc, view) -> {
                                     workspaceView = view;
                                     require(!(view instanceof Context), "workspace-only consumer");
                                     require(arc.from() == input.request().initial() &&
                                                 arc.target() == MID,
                                             "original native arc orientation and uint64 bits");
                                     view.workspace(8, 8);
                                     view.allocate(8, 8);
                                     return true;
                                 }) == SearchSpace.Availability.READY,
                    "real source arcs");
                expect(IllegalStateException.class, () -> workspaceView.remainingWork());
            }
            if (overdraw) {
                context.consume(context.remainingWork() + 1);
                return null;
            }
            if (oversized)
                context.workspace(BYTES * 2, 8);
            final Delegate child = context.delegate(key, input.limits());
            if (nullState)
                return null;
            return new State() {
                @Override
                public Snapshot report() {
                    ++reports;
                    if (reportError != null)
                        throw reportError;
                    if (nullReport)
                        return null;
                    return snapshot(child.snapshot());
                }
                @Override
                public Snapshot advance(Context view, long maximum) {
                    ++advances;
                    require(view.remainingSteps() == maximum,
                            "step slice remains separate from work grant");
                    if (advanceError != null)
                        throw advanceError;
                    if (probe)
                        require(memory.get(ValueLayout.JAVA_LONG, 0) == 91, "retained workspace");
                    return snapshot(child.advance(view, maximum));
                }
                @Override
                public Mutation mutate(Context view, Change change) {
                    ++mutations;
                    lastOperation = change.operation();
                    require(view.remainingSteps() == 0, "mutation does not mint solver steps");
                    if (change.operation() == Operation.UPDATE) {
                        long count = change.changedStates();
                        require(count == 3, "all changed incident states");
                        for (long index = 0; index < count; ++index)
                            view.changedState(index);
                        if (invalidChange)
                            try {
                                view.changedState(count);
                            } catch (IllegalStateException ignored) {
                            }
                    }
                    if (releaseChild) {
                        child.release(view);
                        return new Mutation(IncrementalQuery.Disposition.REFUSED,
                                            SearchQuery.Phase.UNSUPPORTED,
                                            snapshot(child.snapshot()));
                    }
                    if (refuse)
                        return new Mutation(IncrementalQuery.Disposition.REFUSED,
                                            SearchQuery.Phase.UNSUPPORTED,
                                            snapshot(child.snapshot()));
                    var mutation = child.mutate(view);
                    if (mutationError != null)
                        throw mutationError;
                    return new Mutation(contradict ? IncrementalQuery.Disposition.REFUSED
                                                   : mutation.disposition(),
                                        mutation.problem(), snapshot(mutation.current()));
                }
                @Override
                public Status copy(Context view, SearchAlgorithm.PathSink output) {
                    ++copies;
                    if (copyError != null)
                        throw copyError;
                    if (copyRelease)
                        child.release(view);
                    return child.copy(view, output);
                }
                @Override
                public Status cancel() {
                    return Status.READY;
                }
                @Override
                public void close() {
                    ++closes;
                    if (probe)
                        require(memory.get(ValueLayout.JAVA_LONG, 0) == 91,
                                "workspace during retirement");
                    if (closeError != null)
                        throw closeError;
                }
            };
        }
    }
    private static NativeSession.Report run(NativeRegistries root) {
        try (var fixture = new JniSessionContract.Fixture(KEY, root)) {
            var result = fixture.build();
            if (result.session().isEmpty())
                return result.report();
            fixture.session = result.session().orElseThrow();
            return JniSessionContract.finish(fixture.session);
        }
    }
    private static NativeChanges changes(Revision from, Revision to) {
        return NativeChanges
            .create(from, to, new long[] {0, MID, GOAL},
                    new NativeChanges.Limits(16, BYTES, BYTES, WORK, BYTES))
            .changes()
            .orElseThrow();
    }
    private static NativeSession.Mutation
    update(NativeSession session, JniSessionContract.World live, boolean blocked, int version) {
        live.revision = new Revision(7, version + 1);
        try (var original = changes(session.report().snapshot().orElseThrow().search().graph(),
                                    new Revision(900, version));
             var shared = original.share(BYTES).changes().orElseThrow()) {
            original.close();
            return session.update(
                new JniSessionContract.World(new Revision(7, version + 1), blocked), shared,
                new Revision(17, version), OptionalLong.empty(), MUTATE);
        }
    }
    private static void composition() {
        for (String key : List.of("rgn.lpastar", "rgn.dstarlite", "rgn.dstar")) {
            var proxy = new Proxy(key);
            proxy.probe = true;
            try (var root = root()) {
                require(root.addIncremental(KEY, proxy, CAPS).status() == Status.READY,
                        "register native incremental factory");
                try (var fixture = new JniSessionContract.Fixture(KEY, root)) {
                    var session = fixture.open();
                    var report = JniSessionContract.finish(session);
                    require(report.status() == Status.READY,
                            "physical custom repair " + key + report);
                    var path = session.path(16, BYTES);
                    require(path.steps().size() == 3 &&
                                report.snapshot().orElseThrow().search().search().cost() == 6 &&
                                fixture.snapshot.calls > 0,
                            "checked physical path");
                    int reads = proxy.reports;
                    session.report();
                    session.report();
                    require(reads == 1 && proxy.reports == reads, "native cached report");
                    require(root.liveJavaQueries() == 1, "state retained for later repair");
                }
                require(proxy.closes == 1 && root.liveJavaQueries() == 0 &&
                            root.inspect().liveQueries() == 0,
                        "retired state");
                expect(IllegalStateException.class,
                       () -> proxy.memory.get(ValueLayout.JAVA_LONG, 0));
                expect(IllegalStateException.class, () -> proxy.saved.remainingSteps());
            }
        }
    }
    private static void ownership() throws Exception {
        var proxy = new Proxy("rgn.dstarlite");
        var root = root();
        root.addIncremental(KEY, proxy, CAPS);
        try (var fixture = new JniSessionContract.Fixture(KEY, root)) {
            var session = fixture.open();
            root.close();
            fixture.context.close();
            fixture.profile.close();
            fixture.request.close();
            var error = new AtomicReference<Throwable>();
            Thread.ofVirtual()
                .start(() -> {
                    try {
                        session.report();
                    } catch (Throwable failure) {
                        error.set(failure);
                    }
                })
                .join();
            require(error.get() instanceof WrongThreadException, "foreign owner");
            require(JniSessionContract.finish(session).status() == Status.READY,
                    "captures after facade closure");
            require(update(session, fixture.live, true, 2).committed(),
                    "captured registry still repairs");
            require(JniSessionContract.finish(session).status() == Status.NO_PATH,
                    "observed blocked graph");
        }
        require(proxy.closes == 1 && root.liveJavaQueries() == 0, "capture retirement");
        var failure = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try (var owner = root()) {
                    var value = new Proxy("rgn.dstar");
                    owner.addIncremental(KEY, value, CAPS);
                    Thread.sleep(1);
                    require(run(owner).status() == Status.READY, "virtual session");
                } catch (Throwable error) {
                    failure.set(error);
                }
            })
            .join();
        require(failure.get() == null, "virtual identity " + failure.get());
    }
    private static void resources() {
        try (var root = root()) {
            root.addIncremental(KEY, new Proxy("rgn.lpastar"), CAPS);
            try (var fixture = new JniSessionContract.Fixture(KEY, root)) {
                var session = fixture.open();
                require(
                    session.advance(Long.MAX_VALUE).status() == Status.READY,
                    "large explicit slice neither allocates by its size nor changes the work grant");
            }
        }
        for (int kind = 0; kind < 4; ++kind) {
            var proxy = new Proxy("rgn.lpastar");
            proxy.overdraw = kind == 2;
            proxy.oversized = kind == 3;
            try (var root = root(kind == 0 ? 0 : BYTES, kind == 1 ? 0 : 8, CHILDREN)) {
                root.addIncremental(KEY, proxy, CAPS);
                var report = run(root);
                require(report.status() == (kind == 2 ? Status.WORK_LIMIT : Status.MEMORY_LIMIT),
                        "resource refusal " + kind + report);
                if (proxy.overdraw)
                    require(report.failure().isEmpty() && proxy.closes == 0,
                            "absent state leaves no host cause or state to close: " + report);
                require(root.liveJavaQueries() == 0 && root.inspect().liveQueries() == 0,
                        "resource cleanup");
            }
        }
        for (var caps : List.of(new SearchRegistry.DelegationLimits(0, 4, 128),
                                new SearchRegistry.DelegationLimits(8, 0, 128),
                                new SearchRegistry.DelegationLimits(8, 4, 0))) {
            try (var root = root(BYTES, 8, caps)) {
                root.addIncremental(KEY, new Proxy("rgn.lpastar"), CAPS);
                require(run(root).status() != Status.READY, "delegation caps");
            }
        }
        var inner = new Proxy("rgn.dstar");
        var outer = new Proxy("host.inner");
        try (var root = root()) {
            root.addIncremental("host.inner", inner, CAPS);
            root.addIncremental(KEY, outer, CAPS);
            require(run(root).status() == Status.READY && inner.closes == 1 && outer.closes == 1,
                    "nested bounded native delegation");
        }
        var copy = new Proxy("rgn.lpastar");
        copy.copyRelease = true;
        try (var root = root()) {
            root.addIncremental(KEY, copy, CAPS);
            require(run(root).status() != Status.READY, "ignored release during copy refused");
        }
    }
    private static void failures() {
        for (int kind = 0; kind < 6; ++kind) {
            var primary = new IllegalStateException("incremental primary " + kind);
            var secondary = new IllegalStateException("retirement secondary");
            var proxy = new Proxy("rgn.lpastar");
            proxy.closeError = secondary;
            if (kind == 0)
                proxy.createError = primary;
            if (kind == 1)
                proxy.reportError = primary;
            if (kind == 2)
                proxy.advanceError = primary;
            if (kind == 3)
                proxy.copyError = primary;
            proxy.nullState = kind == 4;
            proxy.nullReport = kind == 5;
            try (var root = root()) {
                root.addIncremental(KEY, proxy, CAPS);
                var report = run(root);
                require(report.status() == Status.CALLBACK_FAILURE &&
                            (kind < 4
                                 ? report.failure().orElseThrow() == primary
                                 : report.failure().orElseThrow() instanceof NullPointerException),
                        "first cause " + kind + report);
                require(proxy.closes == (kind == 0 || kind == 4 ? 0 : 1) &&
                            root.liveJavaQueries() == 0 && root.inspect().liveQueries() == 0,
                        "failure cleanup");
                if (kind != 0 && kind != 4)
                    require(root.retirementFailure().orElseThrow() == secondary,
                            "secondary retained separately");
            }
        }
    }
    private static void mutations() {
        var fixed = new Proxy("rgn.dstarlite");
        try (var root = root()) {
            root.addIncremental(KEY, fixed, new IncrementalAlgorithm.Capabilities(false, true));
            try (var fixture = new JniSessionContract.Fixture(KEY, root)) {
                var session = fixture.open();
                require(JniSessionContract.finish(session).status() == Status.READY,
                        "fixed start initial");
                var before = session.report().snapshot().orElseThrow();
                var result = session.reanchor(MID, new Revision(17, 2), MUTATE);
                require(!result.committed() &&
                            result.disposition() == IncrementalQuery.Disposition.REQUIRES_RESTART &&
                            fixed.mutations == 0 &&
                            session.report().snapshot().orElseThrow().initial() == before.initial(),
                        "unprovided moving-start capability refuses before host mutation");
            }
        }
        var noRefresh = new Proxy("rgn.lpastar");
        try (var root = root()) {
            root.addIncremental(KEY, noRefresh, new IncrementalAlgorithm.Capabilities(true, false));
            try (var stopped = new JniStopRecoveryContract.Stopped(KEY, root)) {
                var result = stopped.session.reanchorFromStop(
                    new NativeSession.StoppedDeparture(stopped.observed, 0,
                                                       OptionalLong.of(ACTION)),
                    new Revision(17, 2), MUTATE);
                require(!result.committed() &&
                            result.disposition() == IncrementalQuery.Disposition.REQUIRES_RESTART &&
                            noRefresh.mutations == 0 && stopped.session.sequence().isEmpty(),
                        "unprovided refresh capability never revives a stopped route");
            }
        }
        for (String key : List.of("rgn.lpastar", "rgn.dstarlite", "rgn.dstar")) {
            var proxy = new Proxy(key);
            try (var root = root()) {
                root.addIncremental(KEY, proxy, CAPS);
                try (var fixture = new JniSessionContract.Fixture(KEY, root)) {
                    var session = fixture.open();
                    require(JniSessionContract.finish(session).status() == Status.READY, "initial");
                    long first = session.report().snapshot().orElseThrow().search().totalWork();
                    require(update(session, fixture.live, true, 2).committed(), "accepted closure");
                    require(JniSessionContract.finish(session).status() == Status.NO_PATH,
                            "closed physical graph");
                    require(update(session, fixture.live, false, 3).committed(),
                            "accepted reopening");
                    require(JniSessionContract.finish(session).status() == Status.READY,
                            "repaired physical solution");
                    require(session.report().snapshot().orElseThrow().search().totalWork() > first,
                            "cumulative work");
                    if (!key.equals("rgn.lpastar")) {
                        require(session.reanchor(MID, new Revision(17, 4), MUTATE).committed(),
                                "moving canonical start");
                        require(JniSessionContract.finish(session).status() == Status.READY &&
                                    session.path(16, BYTES).steps().getFirst().state() == MID,
                                "reanchored physical path");
                    }
                }
            }
        }
        var retired = new Proxy("rgn.lpastar");
        var retirement = new IllegalStateException("child retirement");
        retired.closeError = retirement;
        var releasing = new Proxy("host.retired");
        releasing.releaseChild = true;
        try (var root = root()) {
            root.addIncremental("host.retired", retired, CAPS);
            root.addIncremental(KEY, releasing, CAPS);
            try (var fixture = new JniSessionContract.Fixture(KEY, root)) {
                var session = fixture.open();
                require(JniSessionContract.finish(session).status() == Status.READY,
                        "before child retirement");
                var result = update(session, fixture.live, true, 2);
                require(
                    result.committed() && result.problem() == SearchQuery.Phase.CALLBACK_FAILURE &&
                        JniSessionContract.finish(session).status() == Status.CALLBACK_FAILURE &&
                        session.sequence().isEmpty(),
                    "failed child release cannot be ignored after irreversible mutation " + result);
                require(root.retirementFailure().orElseThrow() == retirement &&
                            root.inspect().retirementFailures() == 1,
                        "contained retirement is observable by Java and native release");
            }
            require(retired.closes == 1 && releasing.closes == 1 && root.liveJavaQueries() == 0,
                    "released child never retries cleanup");
        }
        var refresh = new Proxy("rgn.lpastar");
        try (var root = root()) {
            root.addIncremental(KEY, refresh, CAPS);
            try (var stopped = new JniStopRecoveryContract.Stopped(KEY, root)) {
                var result = stopped.session.reanchorFromStop(
                    new NativeSession.StoppedDeparture(stopped.observed, 0,
                                                       OptionalLong.of(ACTION)),
                    new Revision(17, 2), MUTATE);
                require(result.committed() &&
                            refresh.lastOperation == IncrementalAlgorithm.Operation.REFRESH,
                        "explicit stopped refresh " + result);
                require(JniSessionContract.finish(stopped.session).status() == Status.READY,
                        "physical resumed refresh");
            }
        }
        for (int kind = 0; kind < 4; ++kind) {
            var proxy = new Proxy("rgn.lpastar");
            proxy.refuse = kind == 0;
            proxy.contradict = kind == 1;
            proxy.invalidChange = kind == 2;
            var primary = new IllegalStateException("mutation after adoption");
            if (kind == 3)
                proxy.mutationError = primary;
            try (var root = root()) {
                root.addIncremental(KEY, proxy, CAPS);
                try (var fixture = new JniSessionContract.Fixture(KEY, root)) {
                    var session = fixture.open();
                    require(JniSessionContract.finish(session).status() == Status.READY,
                            "before mutation");
                    var result = update(session, fixture.live, true, 2);
                    if (kind == 0)
                        require(
                            !result.committed() &&
                                result.current().snapshot().orElseThrow().search().graph().equals(
                                    new Revision(900, 1)),
                            "pre-adoption refusal preserves data");
                    else {
                        require(result.committed() && result.current().status() != Status.READY,
                                "irreversible adoption cannot fake rollback " + result);
                        require(result.current().snapshot().orElseThrow().search().graph().equals(
                                    new Revision(900, 2)),
                                "candidate revision retained");
                        require(JniSessionContract.finish(session).status() != Status.READY &&
                                    session.sequence().isEmpty(),
                                "accepted terminal error cannot publish an old or candidate route");
                        if (kind == 3)
                            require(result.current().failure().orElseThrow() == primary,
                                    "mutation first cause");
                    }
                }
                require(root.liveJavaQueries() == 0 && root.inspect().liveQueries() == 0,
                        "mutation cleanup");
            }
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
        System.out.println("JNI incremental factories " + category + ": passed");
    }
}

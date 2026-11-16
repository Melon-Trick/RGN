// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.WrongThreadException;
import java.nio.file.Path;
import java.util.concurrent.atomic.AtomicReference;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.configuration.NavigationRequest.Search;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.AgentPlanRequest.SessionRevisions;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.context.NavigationContext.CreationException;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.search.SearchRegistry;
import rgn.support.Revision;
import rgn.support.Status;

/** Captured registry lifetimes and per-query causes. Physical journeys use the
 * integrated C++ solvers; the custom witness only exercises refusal/lifetime. */
public final class SearchContextContract {
    private static final long WORK = 10000000;
    private static final Revision REQUEST = new Revision(22, 1);
    private static final NavigationContext.Limits LIMITS =
        new NavigationContext.Limits(0, 0, 1, 65536, WORK, 1024, 8192);
    private SearchContextContract() {}
    private static void require(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }
    private static SearchRegistry registry(int slots) {
        var built = SearchRegistry.create(new SearchRegistry.Limits(2, 256, 1000, 8192, 8192, slots));
        require(built.report().status() == Status.READY, "registry created");
        return built.registry().orElseThrow();
    }
    private static NavigationContext context(boolean flying, NavigationContextContract.Host host,
                                              SearchRegistry search) {
        return NavigationContextContract.selectedContext(flying, host, LIMITS, search);
    }
    static NavigationProfile profile(boolean flying, String key) {
        if (key == null) return NavigationContextContract.profile(flying);
        try (var builder = NavigationContextContract.profileBuilder(flying,
                 NavigationContextContract.chainSettings(WORK, 65536, 3, 65536))) {
            return builder.routing().search(key, new Search(1024, 2048, 1 << 22)).end()
                .resolve(new Revision(201, 1));
        }
    }
    static AgentPlanRequest request(NavigationContext context, NavigationContextContract.Host host,
                                            boolean flying, String key) {
        var request = context.agent(42, new AgentPlanRequest.Limits(4096));
        boolean transferred = false;
        try (var profile = profile(flying, key)) {
            request.usingProfile(profile).in(NavigationContextContract.world(flying, host))
                .from(NavigationContextContract.initial(flying)).goal(NavigationContextContract.terminal(flying));
            transferred = true;
            return request;
        } finally { if (!transferred) request.close(); }
    }
    private static Throwable refuses(Status status, Runnable action) {
        try { action.run(); throw new AssertionError("Expected refusal " + status); }
        catch (SearchException error) {
            require(error.status() == status, "search refusal: " + error);
            return error.getCause();
        } catch (PlanningException error) {
            require(error.report().status() == status, "planning refusal: " + error.report());
            return error.getCause();
        }
    }
    private static void prepare(AgentPlanRequest request) {
        try (var plan = request.open(REQUEST, WORK)) {
            var report = plan.report();
            for (int step = 0; step < 10000 && report.status() == Status.PLANNING; ++step)
                report = plan.advance(1);
            if (report.status() != Status.READY) throw new PlanningException(report, null);
        }
    }
    private enum Fault { NONE, CREATE, REPORT, ADVANCE, DESTROY }
    private static final class Witness implements SearchAlgorithm {
        Fault fault = Fault.NONE;
        int created, advanced, destroyed;
        Runnable onAdvance;
        final RuntimeException error = new IllegalStateException("isolated factory failure");
        public State create(Input input, Context context) {
            ++created;
            var selected = fault;
            if (selected == Fault.CREATE) throw error;
            return new State() {
                public Snapshot report() {
                    if (selected == Fault.REPORT) throw error;
                    return new Snapshot(input.revision(), SearchQuery.Phase.IN_PROGRESS, 0, 0, 1, 1, 0);
                }
                public Snapshot advance(Context context, long maximum) {
                    ++advanced;
                    if (onAdvance != null) onAdvance.run();
                    if (selected == Fault.ADVANCE) throw error;
                    return report();
                }
                public Status copy(Context context, PathSink output) { return Status.UNSUPPORTED; }
                public Status cancel() { return Status.READY; }
                public void close() { ++destroyed; if (selected == Fault.DESTROY) throw error; }
            };
        }
    }
    private static void journeys() {
        try (var search = registry(0)) {
            var unused = new Witness();
            unused.fault = Fault.CREATE;
            require(search.add("host.unused", unused).status() == Status.READY, "unselected factory");
            for (boolean flying : new boolean[] {false, true}) {
                var host = new NavigationContextContract.Host();
                try (var context = context(flying, host, search);
                     var request = request(context, host, flying, null)) {
                    refuses(Status.AUTHORITY_UNRESOLVED, search::close);
                    try (var plan = request.open(REQUEST, WORK)) {
                        NavigationContextContract.ready(plan);
                        NavigationContextContract.drive(plan.admit(new Revision(45, 1)),
                            new ExecutionDriver(42, new Revision(7, 1), NavigationContextContract.initial(flying)));
                    }
                    request.planning(NavigationContextContract.world(flying, host));
                    try (var session = request.openSession(new SessionRevisions(
                             new Revision(23, 1), new Revision(24, 1), REQUEST), WORK)) {
                        NavigationContextContract.ready(session);
                        require(session.admit(new Revision(45, 1), WORK).committed(), "explicit repair admission");
                        NavigationContextContract.drive(session.execution(),
                            new ExecutionDriver(42, new Revision(7, 1), NavigationContextContract.initial(flying)));
                    }
                }
            }
            SourceCompositionContract.selectedRegistryJourneys(search);
            require(unused.created == 0 && search.inspect().liveJavaQueries() == 0,
                    "native A*/Dijkstra and repair do not consume host state slots");
        }
    }
    private static void contracts() {
        for (boolean flying : new boolean[] {false, true}) {
            var host = new NavigationContextContract.Host();
            var factory = new Witness();
            try (var search = registry(2)) {
                require(search.add("host.witness", factory).status() == Status.READY, "factory registered");
                try (var context = context(flying, host, search);
                     var request = request(context, host, flying, "host.witness")) {
                    factory.fault = Fault.CREATE;
                    require(refuses(Status.CALLBACK_FAILURE, () -> prepare(request)) == factory.error,
                            "factory creation cause preserved through C plan cleanup");
                    factory.fault = Fault.REPORT;
                    require(refuses(Status.CALLBACK_FAILURE, () -> prepare(request)) == factory.error,
                            "partial state report cause preserved");
                    require(factory.destroyed == 1, "partial state destroyed once");
                    factory.fault = Fault.ADVANCE;
                    try (var failed = request.open(REQUEST, WORK)) {
                        factory.fault = Fault.NONE;
                        try (var clean = request.open(new Revision(25, 1), WORK)) {
                            require(refuses(Status.CALLBACK_FAILURE, () -> failed.advance(1)) == factory.error,
                                    "state's advance cause reaches its plan");
                            require(clean.advance(1).status() == Status.PLANNING,
                                    "another query is not contaminated");
                            int calls = factory.advanced;
                            require(refuses(Status.CALLBACK_FAILURE, () -> failed.advance(1)) == factory.error &&
                                        factory.advanced == calls, "terminal cause survives callback reset without retry");
                            require(clean.cancel().status() == Status.CANCELLED, "clean state cancels");
                        }
                    }
                    require(search.inspect().liveJavaQueries() == 0, "all states retired");
                }
                try (var context = context(flying, host, search);
                     var unknown = request(context, host, flying, "host.missing")) {
                    int before = factory.created;
                    refuses(Status.UNSUPPORTED, () -> prepare(unknown));
                    require(factory.created == before, "unknown key has no factory fallback");
                }
                factory.fault = Fault.ADVANCE;
                int before = factory.created;
                SourceCompositionContract.selectedRegistryRefusal(search, "host.witness", factory.error);
                require(factory.created == before + 1 && search.inspect().liveJavaQueries() == 0,
                        "mixed context also invokes and retires the selected factory");
            }
        }
    }
    private static void resources() {
        var host = new NavigationContextContract.Host();
        var factory = new Witness();
        try (var search = registry(1)) {
            search.add("host.witness", factory);
            try (var context = context(false, host, search);
                 var request = request(context, host, false, "host.witness")) {
                try (var first = request.open(REQUEST, WORK)) {
                    refuses(Status.MEMORY_LIMIT, () -> prepare(request));
                    require(factory.created == 1 && search.inspect().liveJavaQueries() == 1,
                            "slot cap refuses before host factory, no eviction");
                    require(first.advance(1).status() == Status.PLANNING, "original state survives refusal");
                }
                try (var next = request.open(REQUEST, WORK)) {
                    require(factory.created == 2, "retired slot reused explicitly");
                    require(next.cancel().status() == Status.CANCELLED, "new query cancellation");
                }
            }
            var caps = new NavigationContext.Limits(0, 0, 1, 65536, WORK, 1024, 0);
            try {
                NavigationContextContract.selectedContext(false, host, caps, search);
                throw new AssertionError("wire refusal missing");
            } catch (NavigationContext.CreationException error) {
                require(error.report().status() == Status.MEMORY_LIMIT, "context wire cap before C creation");
            }
            require(search.inspect().liveJavaQueries() == 0, "failed capture releases borrow");
        }
    }
    private static void ownership() throws Exception {
        var host = new NavigationContextContract.Host();
        var factory = new Witness();
        var search = registry(1);
        search.add("host.witness", factory);
        try (search;
             var context = context(false, host, search);
             var request = request(context, host, false, "host.witness")) {
            refuses(Status.AUTHORITY_UNRESOLVED, search::close);
            var wrong = new AtomicReference<Throwable>();
            Thread.ofPlatform().start(() -> {
                try { context(false, host, search).close(); }
                catch (Throwable error) { wrong.set(error); }
            }).join();
            require(wrong.get() instanceof CreationException failure &&
                        failure.report().status() == Status.WRONG_THREAD &&
                        failure.getCause() instanceof WrongThreadException,
                    "wrong-thread selection refuses capture with its cause");
            try (var plan = request.open(REQUEST, WORK)) {
                factory.onAdvance = () -> {
                    refuses(Status.REENTRANT, search::close);
                    refuses(Status.REENTRANT, () -> request.open(new Revision(26, 1), WORK));
                    refuses(Status.REENTRANT, context::close);
                };
                require(plan.advance(1).status() == Status.PLANNING, "outer query survives refused public reentry");
                factory.onAdvance = null;
                request.close();
                context.close();
                refuses(Status.AUTHORITY_UNRESOLVED, search::close);
                int advanced = factory.advanced;
                require(plan.advance(1).status() == Status.PLANNING && factory.advanced > advanced,
                        "plan still calls its captured strategy after request and context close");
            }
            require(factory.created == 1 && factory.destroyed == 1 && search.inspect().liveJavaQueries() == 0,
                    "plan releases its only query before the registry closes");
        }
    }
    private static void publication() {
        var host = new NavigationContextContract.Host();
        var factory = new Witness();
        factory.fault = Fault.DESTROY;
        var search = registry(1);
        search.add("host.witness", factory);
        try (search) {
            try (var context = context(false, host, search);
                 var request = request(context, host, false, "host.witness")) {
                try (var plan = request.open(REQUEST, WORK)) {
                    require(plan.report().status() == Status.PLANNING && plan.phase(0).isEmpty(),
                            "factory snapshot is not a published executable path");
                    require(plan.cancel().status() == Status.CANCELLED, "cancel before publication");
                }
                var report = search.inspect();
                require(factory.destroyed == 1 && report.liveJavaQueries() == 0 &&
                            report.javaRetirementFailures() == 1 && report.nativeRetirementFailures() == 0 &&
                            report.retirementFailure().orElseThrow() == factory.error,
                        "retirement contained/counted separately from C++ failures");
                factory.fault = Fault.NONE;
                try (var fresh = request.open(REQUEST, WORK)) {
                    require(fresh.advance(1).status() == Status.PLANNING, "retirement cause does not poison next query");
                }
            }
        }
        require(search.retirementFailure().orElseThrow() == factory.error, "retirement cause inspectable after close");
    }
    public static void main(String[] args) throws Exception {
        NavigationContext.load(Path.of(args[0]));
        switch (args[1]) {
            case "journeys" -> journeys();
            case "contracts" -> contracts();
            case "resources" -> resources();
            case "ownership" -> ownership();
            case "publication" -> publication();
            default -> throw new IllegalArgumentException("Unknown context registry category: " + args[1]);
        }
        System.out.println("PASS captured search registry " + args[1]);
    }
}

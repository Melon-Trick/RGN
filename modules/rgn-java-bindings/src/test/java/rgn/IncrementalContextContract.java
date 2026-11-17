// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.WrongThreadException;
import java.nio.file.Path;
import java.util.Optional;
import java.util.Arrays;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Vec3;
import rgn.movement.MovementValidator;
import rgn.movement.State;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.configuration.NavigationRequest.Search;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.AgentPlanRequest.SessionRevisions;
import rgn.navigation.context.AgentPlanRequest.World;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.context.NavigationContext.CreationException;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.search.IncrementalAlgorithm;
import rgn.navigation.search.IncrementalQuery;
import rgn.navigation.search.IncrementalRegistry;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.session.NavigationSession;
import rgn.navigation.session.NavigationSession.Change;
import rgn.support.Revision;
import rgn.support.Status;

/** Captured custom native repair, real physical preparation/commands/receipts. */
public final class IncrementalContextContract {
    private IncrementalContextContract() {}
    private static final long WORK = 10000000;
    private static final Revision WORLD = new Revision(7, 1), REQUEST = new Revision(22, 1);
    private static final SessionRevisions REVISIONS = new SessionRevisions(new Revision(23, 1), new Revision(24, 1), REQUEST);
    private static final IncrementalAlgorithm.Capabilities CAPABILITIES = new IncrementalAlgorithm.Capabilities(true, true);
    private static void require(boolean value, String reason) { if (!value) throw new AssertionError(reason); }
    enum Mode { GROUND, VOLUME, MIXED }
    private static IncrementalAlgorithm.Snapshot snapshot(IncrementalQuery.Report report) {
        var search = report.search(); var stats = search.statistics();
        return new IncrementalAlgorithm.Snapshot(new SearchAlgorithm.Snapshot(search.revision(), search.phase(), search.pathSize(),
            search.cost(), stats.states(), stats.queued(), stats.staleEntries()), 0, 0, 0);
    }
    static final class Factory implements IncrementalAlgorithm {
        final String backend;
        int created, advanced, mutated, copied, retired, changed;
        Runnable onCreate, onAdvance, onClose;
        RuntimeException createError, advanceError, closeError;
        Factory(String backend) { this.backend = backend; }
        public State create(Input input, Context context) {
            ++created;
            if (onCreate != null) onCreate.run();
            if (createError != null) throw createError;
            var child = context.delegate(backend, input.limits());
            var failure = advanceError; var retirement = closeError;
            return new State() {
                public Snapshot report() { return snapshot(child.snapshot()); }
                public Snapshot advance(Context context, long maximum) {
                    ++advanced;
                    if (onAdvance != null) onAdvance.run();
                    if (failure != null) throw failure;
                    return snapshot(child.advance(context, maximum));
                }
                public Mutation mutate(Context context, Change change) {
                    ++mutated;
                    for (long i = 0; i < change.changedStates(); ++i) { context.changedState(i); ++changed; }
                    var result = child.mutate(context);
                    return new Mutation(result.disposition(), result.problem(), snapshot(result.current()));
                }
                public Status copy(Context context, SearchAlgorithm.PathSink sink) { ++copied; return child.copy(context, sink); }
                public Status cancel() { return Status.READY; }
                public void close() { ++retired; if (onClose != null) onClose.run(); if (retirement != null) throw retirement; }
            };
        }
    }
    static IncrementalRegistry registry(int slots, long callbackBytes) {
        return IncrementalRegistry.create(new SearchRegistry.Limits(4, 256, WORK, 32768, callbackBytes, slots),
            new SearchRegistry.DelegationLimits(8, 4, 128)).registry().orElseThrow();
    }
    static SearchRegistry staticRegistry(DelegatingSearchFixture factory) {
        var registry = SearchRegistry.create(new SearchRegistry.Limits(2, 256, WORK, 32768, 65536, 16),
            new SearchRegistry.DelegationLimits(8, 4, 128)).registry().orElseThrow();
        require(registry.add("host.static", factory).status() == Status.READY, "static registry configured");
        return registry;
    }
    static final class Fixture implements AutoCloseable {
        final Mode mode;
        final NavigationContextContract.Host simple = new NavigationContextContract.Host();
        final SourceCompositionContract.Host mixed = new SourceCompositionContract.Host();
        final NavigationContext context;
        Fixture(Mode mode, SearchRegistry search, IncrementalRegistry repair) { this(mode, search, repair, limits(mode)); }
        Fixture(Mode mode, SearchRegistry search, IncrementalRegistry repair, NavigationContext.Limits limits) {
            this.mode = mode;
            context = switch (mode) {
                case GROUND -> NavigationContext.ground(NavigationContextContract.GROUND, simple, limits, search, repair);
                case VOLUME -> NavigationContext.volume(NavigationContextContract.VOLUME, simple, limits, search, repair);
                case MIXED -> NavigationContext.composition(SourceCompositionContract.setup(mixed), limits, search, repair);
            };
        }
        private static NavigationContext.Limits limits(Mode mode) {
            return mode == Mode.MIXED ? SourceCompositionContract.LIMITS : NavigationContextContract.LIMITS;
        }
        State initial() { return mode == Mode.MIXED ? SourceCompositionContract.floor(1, 1) : NavigationContextContract.initial(mode == Mode.VOLUME); }
        State terminal() { return mode == Mode.MIXED ? SourceCompositionContract.floor(15, 2) : NavigationContextContract.terminal(mode == Mode.VOLUME); }
        World world(MovementValidator validator) { return new World(WORLD, new Vec3(0, mode == Mode.VOLUME ? 0 : -10, 0), validator); }
        MovementValidator current() { return mode == Mode.MIXED ? mixed : simple; }
        NavigationProfile profile(String searchKey, String repairKey) {
            if (mode == Mode.MIXED) return SourceCompositionContract.profile(42, Optional.empty(), null,
                builder -> builder.routing().search(searchKey, new Search(4096, 8192, 1 << 24)), repairKey);
            try (var builder = NavigationContextContract.profileBuilder(mode == Mode.VOLUME,
                NavigationContextContract.chainSettings(WORK, 65536, 3, 65536))) {
                return builder.routing().search(searchKey, new Search(1024, 2048, 1 << 22))
                    .repair(repairKey, 1 << 20, 128, new Revision(202, 1)).end().resolve(new Revision(201, 1));
            }
        }
        AgentPlanRequest request(String searchKey, String repairKey, boolean repairing) {
            return request(searchKey, repairKey, repairing, current());
        }
        AgentPlanRequest request(String searchKey, String repairKey, boolean repairing, MovementValidator live) {
            var request = context.agent(42, new AgentPlanRequest.Limits(4096)); boolean transferred = false;
            try (var profile = profile(searchKey, repairKey)) {
                request.usingProfile(profile).in(world(live)).from(initial()).goal(terminal());
                if (repairing) request.planning(world(mode == Mode.MIXED ? new SourceCompositionContract.Host() : new NavigationContextContract.Host()));
                transferred = true; return request;
            } finally { if (!transferred) request.close(); }
        }
        void drive(MovementExecution execution) {
            if (mode == Mode.MIXED) SourceCompositionContract.drive(execution, 42);
            else NavigationContextContract.drive(execution, new ExecutionDriver(42, WORLD, initial()));
        }
        public void close() { context.close(); }
    }
    private static NavigationPlan.Report ready(NavigationPlan plan) {
        var report = plan.report();
        for (int i = 0; i < 10000 && report.status() == Status.PLANNING; ++i) report = plan.advance(64);
        if (report.status() != Status.READY) throw new PlanningException(report, null);
        require(report.phases() > 0, "native static preparation has phases"); return report;
    }
    private static NavigationSession.Report ready(NavigationSession session) {
        var report = session.report();
        for (int i = 0; i < 10000 && report.plan().status() == Status.PLANNING; ++i) report = session.advance(64);
        if (report.plan().status() != Status.READY) throw new PlanningException(report.plan(), null);
        require(report.plan().phases() > 0, "native repair preparation has phases"); return report;
    }
    private static Throwable refuses(Status expected, Runnable action) {
        try { action.run(); throw new AssertionError("Missing refusal " + expected); }
        catch (SearchException failure) { require(failure.status() == expected, "registry refusal " + failure.status()); return failure; }
        catch (PlanningException failure) { require(failure.report().status() == expected, "planning refusal " + failure.report()); return failure.getCause(); }
        catch (CreationException failure) { require(failure.report().status() == expected, "context refusal " + failure.report()); return failure.getCause(); }
    }
    static void repairUnderAuthority(Fixture fixture, AgentPlanRequest request, Factory factory) {
        try (var session = request.openSession(REVISIONS, WORK)) {
            ready(session);
            if (fixture.mode == Mode.MIXED) {
                int before = factory.mutated; SourceCompositionContract.repairJourney(session, fixture.mixed);
                require(factory.mutated > before && factory.changed > 0, "mixed real factory mutation"); return;
            }
            // Ground need not expose a dense range. This snapshot keeps exactly
            // the same physical rules, so the path IDs conservatively overreport
            // an empty set of changed arcs. Mixed exercises a real route change.
            long[] buffer = new long[128];
            var copied = session.copyPath(buffer, 65536);
            require(copied.status() == Status.READY && copied.states() > 0 && copied.states() <= buffer.length,
                "bounded revision-qualified path IDs, no fabricated ordinals");
            long[] ids = Arrays.copyOf(buffer, (int)copied.states());
            var grant = new Revision(45, 1);
            require(session.admit(grant, WORK).committed(), "admit one authority");
            var driver = new ExecutionDriver(42, WORLD, fixture.initial());
            var command = session.propose(driver.current, .125).command().orElseThrow();
            var applied = driver.apply(command, ExecutionDriver.references(session.execution(), command));
            require(session.acknowledge(new Receipt(grant, command.sequence(), Disposition.UNKNOWN, Issue.NONE,
                Status.READY, Optional.empty())).authority() == Authority.UNKNOWN, "unknown receipt fence");
            int before = factory.mutated;
            var world = new Revision(7, 2);
            var result = session.repair(new Change(copied.source(), REVISIONS.graph(), new Revision(24, 2),
                new Revision(22, 2), world, WORK, 65536), ids, new NavigationContextContract.Host());
            require(result.committed() && factory.mutated > before && factory.changed >= ids.length, "native factory accepts new graph");
            require(session.publishWorld(world) == Status.READY && ready(session).episode() == 2, "repaired proposal distinct from execution");
            require(session.admit(new Revision(45, 2), WORK).status() == Status.AUTHORITY_UNRESOLVED
                && session.propose(driver.current, .125).command().isEmpty(), "repair cannot replace engaged authority");
            session.acknowledge(applied); session.requestInterruption(); driver.revise();
            var stop = session.propose(driver.current, .125).command().orElseThrow();
            require(stop.kind() == CommandKind.INTERRUPT && session.acknowledge(driver.apply(stop,
                ExecutionDriver.references(session.execution(), stop))).authority() == Authority.FREE, "observed stop of original authority");
        }
    }
    private static void journeys() {
        for (String backend : new String[]{"rgn.lpastar", "rgn.dstarlite", "rgn.dstar"}) {
            var factory = new Factory(backend); var searchFactory = new DelegatingSearchFixture();
            try (var repair = registry(16, 65536); var search = staticRegistry(searchFactory)) {
                require(repair.add("host.repair", CAPABILITIES, factory).status() == Status.READY, "real repair registry configured");
                for (Mode mode : Mode.values()) {
                    try (var fixture = new Fixture(mode, search, repair)) {
                        refuses(Status.AUTHORITY_UNRESOLVED, repair::close); refuses(Status.AUTHORITY_UNRESOLVED, search::close);
                        try (var request = fixture.request("host.static", "host.repair", false); var plan = request.open(REQUEST, WORK)) {
                            ready(plan); fixture.drive(plan.admit(new Revision(45, 1)));
                        }
                        try (var request = fixture.request("host.static", "host.repair", true)) {
                            try (var session = request.openSession(REVISIONS, WORK)) {
                                ready(session); require(session.admit(new Revision(45, 1), WORK).committed(), "admitted native custom repair path");
                                fixture.drive(session.execution());
                            }
                            repairUnderAuthority(fixture, request, factory);
                        }
                    }
                }
                require(factory.created >= 6 && factory.created == factory.retired && factory.advanced > 0 && factory.copied > 0
                    && searchFactory.created >= 3 && searchFactory.created == searchFactory.closed,
                    "both retained families used and every state retired");
            }
        }
    }
    private static void contracts() {
        for (Mode mode : Mode.values()) {
            var factory = new Factory("rgn.dstarlite");
            try (var repair = registry(4, 65536); var fixture = new Fixture(mode, null, repair)) {
                repair.add("host.repair", CAPABILITIES, factory);
                try (var request = fixture.request("rgn.astar", "absent", true)) {
                    int before = factory.created;
                    refuses(Status.UNSUPPORTED, () -> { try (var session = request.openSession(REVISIONS, WORK)) { ready(session); } });
                    require(factory.created == before, "unknown repair key no fallback");
                }
                var error = new IllegalStateException("per-plan repair error"); factory.advanceError = error;
                try (var request = fixture.request("rgn.astar", "host.repair", true);
                     var failed = request.openSession(REVISIONS, WORK)) {
                    factory.advanceError = null;
                    try (var clean = request.openSession(REVISIONS, WORK)) {
                        require(refuses(Status.CALLBACK_FAILURE, () -> ready(failed)) == error, "original repair cause retained per session");
                        ready(clean); int calls = factory.advanced;
                        require(refuses(Status.CALLBACK_FAILURE, () -> failed.advance(1)) == error && factory.advanced == calls,
                            "terminal error persists without retry or peer contamination");
                    }
                }
                factory.createError = error;
                try (var request = fixture.request("rgn.astar", "host.repair", true)) {
                    require(refuses(Status.CALLBACK_FAILURE, () -> { try (var session = request.openSession(REVISIONS, WORK)) { ready(session); } }) == error,
                        "create cause survives failed open cleanup");
                }
                require(repair.inspect().liveJavaQueries() == 0, "failed contexts release all query states");
            }
        }
    }
    private static void resources() {
        for (String backend : new String[]{"rgn.lpastar", "rgn.dstarlite", "rgn.dstar"}) {
            for (Mode mode : Mode.values()) {
                var factory = new Factory(backend);
                try (var repair = registry(1, 65536); var fixture = new Fixture(mode, null, repair)) {
                    repair.add("host.repair", CAPABILITIES, factory);
                    try (var request = fixture.request("rgn.astar", "host.repair", true)) {
                        long exact;
                        try (var measured = request.openSession(REVISIONS, WORK)) {
                            exact = ready(measured).plan().work();
                        }
                        try (var sufficient = request.openSession(REVISIONS, exact)) {
                            ready(sufficient);
                        }
                        refuses(Status.WORK_LIMIT, () -> {
                            try (var insufficient = request.openSession(REVISIONS, exact - 1)) {
                                ready(insufficient);
                            }
                        });
                    }
                    require(factory.created == factory.retired && repair.inspect().liveJavaQueries() == 0,
                        "exact grant and refusal release every query for " + backend + " in " + mode);
                }
            }
        }
        for (Mode mode : Mode.values()) {
            var factory = new Factory("rgn.dstarlite");
            try (var repair = registry(1, 65536); var fixture = new Fixture(mode, null, repair)) {
                repair.add("host.repair", CAPABILITIES, factory);
                try (var request = fixture.request("rgn.astar", "host.repair", true); var first = request.openSession(REVISIONS, WORK)) {
                    ready(first);
                    refuses(Status.MEMORY_LIMIT, () -> { try (var second = request.openSession(REVISIONS, WORK)) { ready(second); } });
                    require(factory.created == 1 && repair.inspect().liveJavaQueries() == 1 && first.report().plan().status() == Status.READY,
                        "state cap does not evict retained live session");
                }
                var limits = Fixture.limits(mode);
                try {
                    new Fixture(mode, null, repair, new NavigationContext.Limits(limits.maximumChoices(), limits.maximumDurations(),
                        limits.maximumVariants(), limits.maximumBytes(), limits.work(), limits.inputBytes(), 0)).close();
                    throw new AssertionError("wire cap missing");
                } catch (NavigationContext.CreationException failed) { require(failed.report().status() == Status.MEMORY_LIMIT, "pair record under wire quota"); }
                require(repair.inspect().liveJavaQueries() == 0, "failed capture leaves registry borrow available");
            }
        }
    }
    private static void ownership() throws Exception {
        var factory = new Factory("rgn.dstarlite"); var searchFactory = new DelegatingSearchFixture();
        try (var repair = registry(4, 65536);
             var search = staticRegistry(searchFactory);
             var fixture = new Fixture(Mode.GROUND, search, repair)) {
            repair.add("host.repair", CAPABILITIES, factory);
            refuses(Status.AUTHORITY_UNRESOLVED, repair::close);
            for (Mode mode : Mode.values()) {
                var wrong = new AtomicReference<Throwable>();
                Thread.ofPlatform().start(() -> {
                    try (var unexpected = new Fixture(mode, null, repair)) {
                        throw new AssertionError("Foreign-thread registry was captured");
                    } catch (Throwable error) {
                        wrong.set(error);
                    }
                }).join();
                require(wrong.get() instanceof CreationException failure &&
                            failure.report().status() == Status.WRONG_THREAD &&
                            failure.report().work() == 0 &&
                            failure.getCause() instanceof WrongThreadException,
                        "wrong-thread repair registry refuses capture before work in " + mode);
            }
            require(repair.inspect().liveJavaQueries() == 0,
                    "foreign-thread capture opens no repair query");
            try (var request = fixture.request("host.static", "host.repair", true); var session = request.openSession(REVISIONS, WORK)) {
                factory.onAdvance = () -> {
                    refuses(Status.REENTRANT, repair::close); refuses(Status.REENTRANT, search::close);
                    refuses(Status.REENTRANT, () -> request.openSession(REVISIONS, WORK));
                };
                ready(session); factory.onAdvance = null;
            }
            factory.onClose = () -> { refuses(Status.REENTRANT, repair::close); refuses(Status.REENTRANT, search::close); };
            try (var request = fixture.request("host.static", "host.repair", true);
                 var session = request.openSession(REVISIONS, WORK)) {
                request.close();
                fixture.context.close();
                refuses(Status.AUTHORITY_UNRESOLVED, repair::close);
                refuses(Status.AUTHORITY_UNRESOLVED, search::close);
                int advanced = factory.advanced;
                ready(session);
                require(factory.advanced > advanced, "session keeps the repair strategy after request and context close");
            }
            factory.onClose = null;
            require(factory.created == factory.retired && repair.inspect().liveJavaQueries() == 0,
                    "session releases all repair queries before the registry closes");
        }
        // During a direct repair callback only the second role is busy. Capture
        // must release the first borrow without erasing the active repair cause.
        var guardFactory = new Factory("rgn.dstarlite");
        var staticFactory = new DelegatingSearchFixture();
        try (var selectedRepair = registry(4, 65536); var search = staticRegistry(staticFactory)) {
            var error = new IllegalStateException("cause after failed second borrow");
            guardFactory.advanceError = error;
            guardFactory.onAdvance = () -> {
                refuses(Status.REENTRANT, () -> new Fixture(Mode.GROUND, search, selectedRepair).close());
                refuses(Status.REENTRANT, search::inspect);
            };
            selectedRepair.add("host.repair", CAPABILITIES, guardFactory);
            try (var direct = selectedRepair.open(new IncrementalQueryContract.Graph(1, false),
                IncrementalQueryContract.input("host.repair")).query().orElseThrow()) {
                require(IncrementalQueryContract.run(direct).search().phase() == SearchQuery.Phase.CALLBACK_FAILURE
                    && direct.callbackFailure().orElseThrow() == error, "failed pair capture preserves running query diagnostic");
            }
            require(search.inspect().status() == Status.READY && selectedRepair.inspect().liveJavaQueries() == 0,
                "both registry scopes usable after failed pair acquisition");
        }
    }
    private static void publication() {
        for (Mode mode : Mode.values()) {
            var factory = new Factory("rgn.dstarlite"); var error = new IllegalStateException("retirement error");
            try (var repair = registry(4, 65536); var fixture = new Fixture(mode, null, repair)) {
                repair.add("host.repair", CAPABILITIES, factory);
                var blocked = (MovementValidator)(body, phase, bounds, work) -> new MovementValidator.Validation(Status.COLLISION, 1);
                try (var request = fixture.request("rgn.astar", "host.repair", true, blocked)) {
                    try (var session = request.openSession(REVISIONS, WORK)) {
                        var report = session.report().plan();
                        for (int i = 0; i < 10000 && report.status() == Status.PLANNING; ++i) report = session.advance(64).plan();
                        require(report.status() == Status.REFUSED || report.status() == Status.NO_PATH || report.status() == Status.COLLISION,
                            "live collision refuses publication: " + report);
                        require(report.phases() == 0 && !session.admit(new Revision(45, 1), WORK).committed(),
                            "blocked current world publishes no executable path or admission");
                        try {
                            require(session.propose(new ExecutionDriver(42, WORLD, fixture.initial()).current, .125).command().isEmpty(),
                                "unadmitted session cannot issue a command");
                        } catch (ExecutionException failure) {
                            require(failure.status() == Status.INVALID, "no execution owner exists before admission");
                        }
                    } catch (PlanningException failure) {
                        require(failure.report().status() == Status.REFUSED || failure.report().status() == Status.NO_PATH
                            || failure.report().status() == Status.COLLISION, "failed opening reports actual collision refusal");
                    }
                }
                factory.closeError = error;
                try (var request = fixture.request("rgn.astar", "host.repair", true); var session = request.openSession(REVISIONS, WORK)) { ready(session); }
                var report = repair.inspect();
                require(report.liveJavaQueries() == 0 && report.javaRetirementFailures() == 1 && report.nativeRetirementFailures() == 1
                    && repair.retirementFailure().orElseThrow() == error, "retirement error isolated and counted once");
                factory.closeError = null;
                try (var request = fixture.request("rgn.astar", "host.repair", true); var session = request.openSession(REVISIONS, WORK)) { ready(session); }
            }
        }
    }
    public static void main(String[] args) throws Exception {
        NavigationContext.load(Path.of(args[0]));
        switch (args[1]) {
            case "journeys" -> journeys(); case "contracts" -> contracts(); case "resources" -> resources();
            case "ownership" -> ownership(); case "publication" -> publication();
            default -> throw new IllegalArgumentException("Unknown incremental context category: " + args[1]);
        }
        System.out.println("PASS captured incremental registry " + args[1]);
    }
}

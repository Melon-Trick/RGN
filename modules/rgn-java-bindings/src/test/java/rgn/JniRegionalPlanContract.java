// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.AbstractList;
import java.util.Iterator;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;
import java.util.function.DoubleFunction;
import java.util.function.Function;
import java.util.function.Supplier;
import rgn.RegionalRouteContract.DetailKind;
import rgn.geometry.Bounds;
import rgn.geometry.PlacementRotation;
import rgn.geometry.Rotation;
import rgn.geometry.Vec3;
import rgn.internal.jni.navigation.execution.NativeExecution;
import rgn.internal.jni.navigation.execution.BoundExecution;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.plan.BoundPlan;
import rgn.internal.jni.navigation.profile.BoundProfile;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.regional.NativeRegionalWorld;
import rgn.internal.jni.navigation.regional.NativeRegionalRouteQuery;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchStrategy;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.MovementModel;
import rgn.movement.MovementStatus;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.movement.MovementRefusal;
import rgn.movement.State;
import rgn.movement.Observation;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.profile.NavigationProfile;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.regional.RegionalGeometry;
import rgn.navigation.regional.RegionalMovementReference;
import rgn.navigation.regional.RegionalRefinement;
import rgn.navigation.regional.RegionalRefinement.Departure;
import rgn.navigation.regional.RegionalRefinement.ProfiledSourceProvider;
import rgn.navigation.regional.RegionalRefinement.SourceProvider.InDomain;
import rgn.navigation.regional.RegionalRoute;
import rgn.navigation.regional.RegionalWorld;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.navigation.search.SearchSpace.Context;
import rgn.navigation.source.MovementSource;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Real regional windows, host effects and bounded allocator captures after staging. */
public final class JniRegionalPlanContract {
    static final long BODY = Long.MIN_VALUE + 42;
    private static final long BYTES = 1 << 20, WORK = 1000000;
    private static final Revision WORLD = new Revision(7, 2), EXECUTION = new Revision(500, 1);
    private static void require(boolean condition, String message) {
        if (!condition)
            throw new AssertionError(message);
    }
    private static void expect(Class<? extends Throwable> type, Runnable operation) {
        try {
            operation.run();
        } catch (Throwable failure) {
            if (type.isInstance(failure))
                return;
            throw failure;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    private static Revision region(int index) { return new Revision(100 + index, 1); }
    private static final class Source implements MovementSource {
        final Revision revision;
        final double offset;
        Source(int index) {
            revision = region(index);
            offset = 2 * index;
        }
        public Revision revision() { return revision; }
        public Node state(long id, Context context) {
            context.consume(1);
            return new Node(id >= 0 && id <= 2 ? Availability.READY : Availability.INVALID,
                            id >= 0 && id <= 2
                                ? Optional.of(JniMovementSourceContract.state(offset + id))
                                : Optional.empty());
        }
        Transition edge(long from) {
            return new Transition(from, from + 1, from, 0,
                                  new MovementModel.Request(
                                      JniMovementSourceContract.state(offset + from),
                                      JniMovementSourceContract.state(offset + from + 1), BODY, 1));
        }
        public Availability expand(long id, Sink sink, Context context) {
            context.consume(1);
            if (id < 0 || id > 2)
                return Availability.INVALID;
            if (id < 2)
                sink.offer(edge(id));
            return Availability.READY;
        }
        public Lookup describe(long action, Context context) {
            context.consume(1);
            return new Lookup(action >= 0 && action < 2 ? Availability.READY : Availability.INVALID,
                              action >= 0 && action < 2 ? Optional.of(edge(action))
                                                        : Optional.empty());
        }
    }
    static final class Fixture implements AutoCloseable {
        final MovementCatalogue models =
            MovementCatalogue
                .create(new Revision(90, 1),
                        List.of(new MovementCatalogue.Entry(
                            "host",
                            new MovementCatalogue.Declared(
                                new Revision(4, 1), JniModelOwnersContract.description(false)),
                            new MovementCatalogue.Generation(.1, List.of(1.)))),
                        new MovementCatalogue.Limits(8, 4096, 8, BYTES, BYTES, WORK, BYTES))
                .catalogue()
                .orElseThrow();
        final NativeProfile profile = JniMovementSourceContract.profile("rgn.astar");
        final JniSessionContract.World host = new JniSessionContract.World();
        final NativeRegionalWorld world;
        int loads;
        QueryContext borrowed;
        RuntimeException error;
        Runnable nested;
        boolean stale, missing, changeWorld;
        Fixture() { this(BYTES); }
        Fixture(long sharedBytes) { this(sharedBytes, false); }
        Fixture(long sharedBytes, boolean exclusiveClose) {
            world =
                exclusiveClose
                    ? (NativeRegionalWorld)RegionalWorld.open(host, sharedBytes)
                    : NativeRegionalWorld.create(host, BYTES, sharedBytes).world().orElseThrow();
        }
        RegionalRefinement.SourceLoad loadSource(Revision requested, QueryContext context) {
            return loadSource(requested, context, Optional.empty());
        }
        RegionalRefinement.SourceLoad loadSource(Revision requested, QueryContext context,
                                                 Optional<Domain> domain) {
            loads++;
            borrowed = context;
            context.consume(1);
            if (nested != null)
                nested.run();
            if (error != null)
                throw error;
            if (changeWorld)
                host.revision = new Revision(7, 3);
            if (missing)
                return new RegionalRefinement.SourceLoad(Status.MISSING_DATA, Optional.empty());
            int index = Math.toIntExact(requested.identity() - 100);
            var source = new Source(stale ? index + 1 : index);
            var data = new RegionalRefinement.SourceRegion(
                source, models,
                new Bounds(new Vec3(2 * index - 1, -1, -1), new Vec3(2 * index + 3, 1, 1)),
                RegionalRouteContract.REST, Optional.empty(), BYTES,
                new MovementSource.Limits(BYTES), domain);
            return new RegionalRefinement.SourceLoad(Status.READY, Optional.of(data));
        }
        RegionalRefinement.Result sourceWindow(RegionalRoute guide,
                                               NavigationProfile selectedProfile, int index) {
            return guide.refineSource(
                index, physicalWindow(this, selectedProfile, new Revision(400 + index, 1), BYTES),
                this::loadSource, world);
        }
        NavigationProfile selectedProfile() {
            return BoundProfile.adopt(profile.share(BYTES).profile().orElseThrow());
        }
        void retireInputs() {
            models.close();
            profile.close();
            world.close();
        }
        public void close() { retireInputs(); }
    }
    private static NativePlan.Report ready(NativePlan plan) {
        var report = plan.report();
        for (int step = 0; report.status() == Status.PLANNING && step < 32; step++)
            report = plan.advance(1024);
        require(report.status() == Status.READY, "actual regional preparation " + report);
        return report;
    }
    private static void admit(NativePlan plan) {
        var result = plan.admit(EXECUTION);
        require(result.committed() && result.status() == Status.READY,
                "regional admission " + result);
    }
    private static ExecutionDriver driver() {
        return new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0));
    }
    private static final Revision TOPOLOGY = new Revision(Long.MIN_VALUE + 700, 1);
    private static final long FIRST = Long.MIN_VALUE + 800, GOAL = FIRST + 2;
    private static final long FIRST_ACTION = Long.MIN_VALUE + 900;
    private static final long LOOKUP_BYTES = BYTES;

    private static final class Guide implements RegionalRoute.Host {
        int anchors, links;
        boolean missing, acrossRegions, overdraw;
        RuntimeException failure;

        RegionalRoute open() {
            return RegionalRoute.open(
                new RegionalRoute.Input(
                    TOPOLOGY, FIRST, GOAL, BODY, SearchStrategy.A_STAR, true,
                    new RegionalRoute.Limits(WORK, 32, 64, BYTES, 1, 128, BYTES)),
                this);
        }

        @Override
        public RegionalRoute.Evaluation evaluate(long state, long availableWork) {
            return new RegionalRoute.Evaluation(Status.READY, 0, 1);
        }

        @Override
        public RegionalRoute.Expansion expand(long state, long capacity, long availableWork) {
            var edges = state == GOAL ? List.<RegionalRoute.Edge>of()
                                      : List.of(new RegionalRoute.Edge(
                                            state + 1, FIRST_ACTION + (state - FIRST), 1, 0));
            return new RegionalRoute.Expansion(Status.READY, edges, 1);
        }

        @Override
        public RegionalRoute.AnchorLookup anchor(long state, long availableWork) {
            anchors++;
            if (missing)
                return new RegionalRoute.AnchorLookup(Status.MISSING_DATA, null, 1);
            int index = Math.toIntExact(state - FIRST);
            require(index >= 0 && index <= GOAL - FIRST, "anchor preserves the state identity");
            var anchor = new RegionalRoute.Anchor(region(acrossRegions ? index : 0),
                                                  acrossRegions ? 0 : index);
            return new RegionalRoute.AnchorLookup(Status.READY, anchor,
                                                  overdraw ? availableWork + 1 : 1);
        }

        @Override
        public RegionalRoute.PortLookup port(long from, long target, long action,
                                             long availableWork) {
            links++;
            require((from == FIRST || from == FIRST + 1) && target == from + 1 &&
                        action == FIRST_ACTION + (from - FIRST),
                    "lookup uses the original full-width state and action identities");
            if (failure != null)
                throw failure;
            return new RegionalRoute.PortLookup(Status.READY, Optional.empty(), 1);
        }
    }

    private static void guideComposition() {
        var guide = new Guide();
        try (var f = new Fixture();
             var profile = BoundProfile.adopt(f.profile.share(BYTES).profile().orElseThrow());
             var route = guide.open()) {
            var report = route.advance(32);
            require(report.status() == Status.READY && report.pathSteps() == 3,
                    "search finds the original three-step itinerary");
            var physical = physicalWindow(f, profile, new Revision(1500, 1), BYTES);
            var reads = new AtomicInteger();
            try (var result = route.refineInWorld(0, physical, (revision, bytes, work) -> {
                f.loads++;
                return declaredRegion(revision, true, true, reads);
            }, f.world)) {
                require(guide.anchors == 2 && guide.links == 1 && f.loads == 1,
                        "resolve one same-region step and load only its one region");
                var plan = BoundPlan.nativeValue(result.plan());
                require(plan.regionalStop().isEmpty(), "planning produces no stop evidence");
                route.close();
                f.retireInputs();
                ready(plan);
                admit(plan);
                var driver = driver();
                JniExecutionContract.begin(plan, driver);
                plan.requestInterruption();
                var interruption = JniExecutionContract.command(plan.propose(driver.current, .25));
                require(plan.regionalStop().isEmpty(), "await confirmation of the interruption");
                settle(plan, driver, interruption);
                var stopped = plan.regionalStop().orElseThrow();
                require(
                    stopped.observation().equals(driver.current) &&
                        stopped.topologyIdentity() == TOPOLOGY.identity() &&
                        stopped.destination() == GOAL && plan.regionalResidentBytes() == 0,
                    "observed stop preserves the full-width destination and releases the window");
            }
        }
    }

    private static void guideContracts() {
        var guide = new Guide();
        var other = new Guide();
        var window = new Revision(1500, 1);
        try (var route = guide.open(); var separate = other.open()) {
            require(route.advance(32).status() == Status.READY &&
                        separate.advance(32).status() == Status.READY,
                    "two hosts may share a revision and own distinct guides");
            require(route.resolve(2, window, LOOKUP_BYTES).status() == Status.INVALID &&
                        guide.anchors == 0 && guide.links == 0,
                    "out-of-range step stops before topology lookup");
            guide.missing = true;
            require(route.resolve(0, window, LOOKUP_BYTES).status() == Status.MISSING_DATA,
                    "missing anchor preserves the lookup status");
            guide.missing = false;
            guide.acrossRegions = true;
            require(route.resolve(0, window, LOOKUP_BYTES).status() == Status.INVALID,
                    "crossing between regions requires the actual port");
            require(other.anchors == 0 && other.links == 0 &&
                        separate.resolve(0, window, LOOKUP_BYTES).status() == Status.READY &&
                        other.anchors == 2 && other.links == 1,
                    "the query resolves against its own captured host");
        }
    }

    private static void guideOwnership() throws Exception {
        var guide = new Guide();
        var window = new Revision(1500, 1);
        try (var route = guide.open()) {
            require(route.advance(32).status() == Status.READY, "guide ready for inspection");
            var cause = new IllegalArgumentException("regional lookup failure");
            guide.failure = cause;
            try {
                route.resolve(0, window, LOOKUP_BYTES);
                throw new AssertionError("the callback failure was lost");
            } catch (IllegalArgumentException caught) {
                require(caught == cause, "lookup preserves the original exception");
            }
            guide.failure = null;
            var otherThread = new AtomicReference<Throwable>();
            Thread.ofVirtual()
                .start(() -> {
                    try {
                        route.resolve(0, window, LOOKUP_BYTES);
                    } catch (Throwable failure) {
                        otherThread.set(failure);
                    }
                })
                .join();
            require(otherThread.get() instanceof WrongThreadException &&
                        route.resolve(0, window, LOOKUP_BYTES).status() == Status.READY,
                    "reject access from a foreign thread and preserve the guide on its owner");
        }
    }

    private static void guideResources() {
        var guide = new Guide();
        try (var route = guide.open()) {
            require(route.advance(32).status() == Status.READY, "guide ready before lookup");
            guide.overdraw = true;
            require(route.resolve(0, new Revision(1500, 1), LOOKUP_BYTES).status() ==
                            Status.WORK_LIMIT &&
                        guide.links == 0,
                    "overdrawn anchor prevents link lookup");
        }
    }

    private static void observeStagedRoute(NativePlan plan, ExecutionDriver driver, Revision permit,
                                           State expected, long goal) {
        for (int step = 0; plan.regionalFrontier().isEmpty() && step < 32; ++step)
            settle(plan, driver, JniExecutionContract.command(plan.propose(driver.current, .25)));
        require(plan.regionalFrontier().isPresent(), "actual guide frontier reached");
        var continuation = driver.current.state().equals(expected)
                               ? plan.propose(driver.current, .25)
                               : plan.proposeRegionalContinuation(
                                     driver.current, new Revision(permit.identity(), 2));
        settle(plan, driver, JniExecutionContract.command(continuation));
        JniExecutionContract.stop(plan, driver);
        var stopped = plan.regionalStop().orElseThrow();
        require(stopped.topologyIdentity() == TOPOLOGY.identity() &&
                    stopped.destination() == goal && stopped.observation().equals(driver.current) &&
                    plan.regionalResidentBytes() == 0,
                "transferred window keeps original destination after applied stop");
    }
    private static void liveRouteConsumers() {
        long goal = 2;
        var input = new RegionalRoute.Input(TOPOLOGY, 0, goal, BODY, SearchStrategy.A_STAR, true,
                                             new RegionalRoute.Limits(WORK, 32, 64, BYTES, 2, 128,
                                                                      BYTES));
        try (var f = new Fixture();
             var profile = BoundProfile.adopt(f.profile.share(BYTES).profile().orElseThrow());
             var route =
                 RegionalRoute.open(input, new RegionalRouteContract.Host(false, false, 0, goal))) {
            var rows = new AtomicInteger();
            RegionalRefinement.Provider provider = (revision, bytes, work) -> {
                f.loads++;
                if (f.nested != null)
                    f.nested.run();
                return declaredRegion(revision, true, true, rows);
            };
            var window = new Revision(1750, 1);
            var physical = physicalWindow(f, profile, window, BYTES);
            var pending = refusedWindow(Status.ABSENT,
                                        () -> route.refineInWorld(0, physical, provider, f.world));
            require(pending.report().work() == 0 && f.loads == 0,
                    "a planning route never invokes the physical provider");
            var report = route.advance(32);
            require(report.status() == Status.READY, "public callbacks produce a found route");
            var nextRevision = new Revision(TOPOLOGY.identity(), TOPOLOGY.revision() + 1);
            f.nested = () -> expect(IllegalStateException.class,
                                    () -> route.publishRevision(nextRevision));
            try (var first = route.refineInWorld(0, physical, provider, f.world)) {
                f.nested = null;
                require(first.lookupWork() > 0 && !first.finalStep() &&
                            first.detailResidentBytes() > 0 &&
                            first.detailPeakBytes() >= first.detailResidentBytes() &&
                            route.report().work() == report.work() + first.lookupWork() &&
                            f.loads == 2,
                        "lookup debits the route and loads the selected two regions");
                var plan = BoundPlan.nativeValue(first.plan());
                ready(plan);
                admit(plan);
                var previous = route.report().work();
                var permit = new Revision(1790, 1);
                State expected;
                try (var second = route.refineInWorld(
                         1, physicalWindow(f, profile, new Revision(1751, 1), BYTES), provider,
                         f.world)) {
                    require(second.finalStep() && f.loads == 4 &&
                                first.lookupWork() - second.lookupWork() == report.pathSteps() &&
                                route.report().work() - previous == second.lookupWork(),
                            "the second window reuses the cached path and only charges lookup");
                    var next = BoundPlan.nativeValue(second.plan());
                    ready(next);
                    expected = next.sequence().orElseThrow().initial();
                    require(plan.stageRegional(next, permit, BYTES) == MovementStatus.READY,
                            "the existing authority stages the live successor");
                }
                var spent = new RegionalRefinement.Profiled(
                    f.host.revision, window, RegionalRouteContract.REST, profile,
                    new RegionalRefinement.WindowLimits(0, LOOKUP_BYTES, BYTES, BYTES));
                long beforeSpent = route.report().work();
                var noWork = refusedWindow(Status.WORK_LIMIT,
                                           () -> route.refineInWorld(0, spent, provider, f.world));
                require(noWork.report().work() == 0 && route.report().work() > beforeSpent &&
                            f.loads == 4,
                        "guide lookup does not renew the empty physical grant");
                require(route.publishRevision(nextRevision) == Status.READY,
                        "release the route borrow after physical opening");
                var stale = refusedWindow(
                    Status.STALE, () -> route.refineInWorld(0, physical, provider, f.world));
                require(stale.report().work() == 0 && f.loads == 4,
                        "a stale query opens no further regional windows");
                route.close();
                f.retireInputs();
                observeStagedRoute(plan, driver(), permit, expected, goal);
            }
        }
    }
    private static <T> List<T> trackRows(List<T> values, AtomicInteger reads) {
        return new AbstractList<>() {
            public int size() { return values.size(); }
            public T get(int index) {
                throw new AssertionError("regional transfer must use sequential iteration");
            }
            public Iterator<T> iterator() {
                var iterator = values.iterator();
                return new Iterator<>() {
                    public boolean hasNext() { return iterator.hasNext(); }
                    public T next() {
                        reads.incrementAndGet();
                        return iterator.next();
                    }
                };
            }
        };
    }

    private static RegionalRefinement.Load declaredRegion(Revision revision, boolean complete,
                                                            boolean connected, AtomicInteger reads) {
        return declaredRegion(revision, complete, connected, reads, JniMovementSourceContract::state);
    }
    private static RegionalRefinement.Load declaredRegion(Revision revision, boolean complete,
        boolean connected, AtomicInteger reads, DoubleFunction<State> state) {
        var offset = 2 * (revision.identity() - 100);
        var bounds = new Bounds(new Vec3(offset - 1, -1, -1), new Vec3(offset + 3, 1, 1));
        var movement = new CubicMovement(new Revision(4, 1), 20, 100, 100, 10, 0, 1, 2, 1, 3,
                                         MovementMetric.SPATIAL, Contact.ENDPOINT_SUPPORT,
                                         EndpointSupport.FORBIDDEN);
        var edges = connected ? List.of(new RegionalRefinement.Edge(1, movement),
                                        new RegionalRefinement.Edge(2, movement))
                              : List.<RegionalRefinement.Edge>of();
        var nodes = List.of(
            new RegionalRefinement.Node(state.apply(offset), 0, connected ? 1 : 0),
            new RegionalRefinement.Node(state.apply(offset + 1),
                                        connected ? 1 : 0, connected ? 1 : 0),
            new RegionalRefinement.Node(state.apply(offset + 2), edges.size(), 0));
        return new RegionalRefinement.Load(Status.READY, new RegionalRefinement.Region(
            revision, bounds, trackRows(nodes, reads), trackRows(edges, reads), complete), 1);
    }

    @SuppressWarnings("unchecked")
    private static RegionalRefinement.Load pollutedRegion(Revision revision, AtomicInteger reads) {
        var region = declaredRegion(revision, true, true, reads).region();
        List<?> wrongNodes = List.of(region.edges().iterator().next());
        var nodes = (List<RegionalRefinement.Node>)wrongNodes;
        return new RegionalRefinement.Load(Status.READY, new RegionalRefinement.Region(
            revision, region.bounds(), nodes, List.of(), true), 1);
    }

    private static RegionalRefinement.Profiled physicalWindow(Fixture fixture,
                                                              NavigationProfile profile,
                                                              Revision window, long transferBytes) {
        return new RegionalRefinement.Profiled(
            fixture.host.revision, window, RegionalRouteContract.REST, profile,
            new RegionalRefinement.WindowLimits(WORK, LOOKUP_BYTES, transferBytes, BYTES));
    }

    private static PlanningException refusedWindow(Status expected,
                                                   Supplier<RegionalRefinement.Result> open) {
        try (var result = open.get()) {
            throw new AssertionError("Expected " + expected + " but opened " +
                                     result.plan().report());
        } catch (PlanningException refusal) {
            require(refusal.report().status() == expected,
                    "Expected " + expected + ", received " + refusal.report());
            return refusal;
        }
    }

    private static void sourceProvider() {
        long goal = 1;
        var window = new Revision(1905, 1);
        try (var f = new Fixture(); var profile = f.selectedProfile();
             var route = sourceGuide(goal)) {
            RegionalRefinement.SourceProvider provider = f::loadSource;
            var selected = physicalWindow(f, profile, window, BYTES);
            refusedWindow(Status.MEMORY_LIMIT,
                          ()
                              -> route.refineSource(0, physicalWindow(f, profile, window, 0),
                                                    provider, f.world));
            require(f.loads == 0, "descriptor cap is checked before the acquisition callback");
            try (var withMovements = RegionalCatalogueContract.profile(DetailKind.GROUND)) {
                long before = route.report().work();
                refusedWindow(
                    Status.UNSUPPORTED,
                    ()
                        -> route.refineSource(0, physicalWindow(f, withMovements, window, BYTES),
                                              provider, f.world));
                require(f.loads == 0 && route.report().work() == before,
                        "source catalogue cannot substitute its models for explicit selections");
            }
            refusedWindow(
                Status.WORK_LIMIT, () -> route.refineSource(0, selected, (requested, context) -> {
                    require(!context.consume(context.remainingWork() + 1), "overdraw refused");
                    return provider.load(requested, context);
                }, f.world));
            var smallTransfer = physicalWindow(f, profile, window, 4096);
            refusedWindow(Status.MEMORY_LIMIT,
                          () -> route.refineSource(0, smallTransfer, (requested, context) -> {
                              expect(IllegalStateException.class, () -> context.allocate(4096, 8));
                              return provider.load(requested, context);
                          }, f.world));
            f.stale = true;
            refusedWindow(Status.STALE, () -> route.refineSource(0, selected, provider, f.world));
            f.stale = false;
            require(f.loads == 3 && f.world.residentBytes() == 0,
                    "failed acquisitions do not load the second region or retain memory");
            try (var result = route.refineSource(0, selected, provider, f.world)) {
                require(result.finalStep() && f.loads == 5 && result.detailResidentBytes() > 0,
                        "source provider acquires the selected two regions");
                expect(IllegalStateException.class, f.borrowed::remainingWork);
                f.models.close();
                route.close();
                var plan = BoundPlan.nativeValue(result.plan());
                ready(plan);
                admit(plan);
                var driver = driver();
                JniExecutionContract.begin(plan, driver);
                settle(plan, driver,
                       JniExecutionContract.command(plan.propose(driver.current, .25)));
                require(driver.current.state().position().x() > 0,
                        "observed source-backed movement");
                JniExecutionContract.stop(plan, driver);
                var stopped = plan.regionalStop().orElseThrow();
                require(stopped.topologyIdentity() == TOPOLOGY.identity() &&
                            stopped.destination() == goal &&
                            stopped.observation().equals(driver.current) &&
                            plan.regionalResidentBytes() == 0,
                        "retained source and catalogue preserve the stop and release detail");
            }
        }
    }

    private static NavigationProfile sourceProfile(String key, Revision model, double distance,
                                                   double duration, Domain... domains) {
        return sourceProfile(List.of(sourceChoice(key, model, distance, duration)), domains);
    }

    private static MovementCatalogue.Entry sourceChoice(String key, Revision model, double distance,
                                                        double duration) {
        return new MovementCatalogue.Entry(
            key, new MovementCatalogue.Declared(model, JniModelOwnersContract.description(false)),
            new MovementCatalogue.Generation(distance, List.of(duration)));
    }

    private static NavigationProfile sourceProfile(List<MovementCatalogue.Entry> choices,
                                                   Domain... domains) {
        var catalogueRevision = new Revision(1920, 1);
        var keys = choices.stream().map(MovementCatalogue.Entry::key).toArray(String[] ::new);
        try (var catalogue =
                 MovementCatalogue
                     .create(catalogueRevision, choices,
                             new MovementCatalogue.Limits(8, 4096, 8, BYTES, BYTES, WORK, BYTES))
                     .catalogue()
                     .orElseThrow();
             var selection =
                 catalogue.select(new MovementCatalogue.SelectionLimits(8, 4096, 8, BYTES), keys);
             var builder = NavigationProfile.profile(
                 NavigationContextContract.chainSettings(WORK, BYTES, 0, BYTES, choices.size()))) {
            if (domains.length != 0)
                builder.commonRoutingDomains(domains);
            return builder.movements(selection)
                .routing(SearchStrategy.A_STAR)
                .execution(new PreparationSettings(1e-6, 1e-6, 1e-6, .25))
                .limits(new NavigationProfile.Limits(64, 128, BYTES, BYTES, BYTES, 16, BYTES, BYTES,
                                                     BYTES))
                .resolve(catalogueRevision);
        }
    }

    private static void sourceDomains() {
        var model = new Revision(4, 1);
        var window = new Revision(1925, 1);
        for (var domain : Domain.values()) {
            var opposite = domain == Domain.GROUND ? Domain.VOLUME : Domain.GROUND;
            try (var fixture = new Fixture(); var route = localSourceGuide();
                 var profile = sourceProfile("host", model, 1, 1, domain)) {
                var physical = physicalWindow(fixture, profile, window, BYTES);
                ProfiledSourceProvider legacy = fixture::loadSource;
                long before = route.report().work();
                refusedWindow(Status.UNSUPPORTED,
                              () -> route.refineSource(0, physical, legacy, fixture.world));
                refusedWindow(Status.UNSUPPORTED,
                              ()
                                  -> route.refineSource(0, physical, new InDomain(opposite, legacy),
                                                        fixture.world));
                require(fixture.loads == 0 && route.report().work() == before,
                        "fixed provider domains are checked before guide work or acquisition");
                try (var result = route.refineSource(0, physical, new InDomain(domain, legacy),
                                                     fixture.world)) {
                    ready(BoundPlan.nativeValue(result.plan()));
                    require(fixture.loads == 1,
                            "untagged region inherits the fixed provider domain");
                }
                ProfiledSourceProvider conflict =
                    (revision,
                     context) -> fixture.loadSource(revision, context, Optional.of(opposite));
                refusedWindow(Status.INVALID,
                              ()
                                  -> route.refineSource(0, physical, new InDomain(domain, conflict),
                                                        fixture.world));
                require(fixture.loads == 2 && fixture.world.residentBytes() == 0,
                        "a conflicting returned tag cannot leave a resident window");
            }
        }
        try (var fixture = new Fixture(); var route = sourceGuide(1);
             var profile = fixture.selectedProfile()) {
            var physical = physicalWindow(fixture, profile, window, BYTES);
            RegionalRefinement.SourceProvider mixed = (revision, context)
                -> fixture.loadSource(
                    revision, context,
                    Optional.of(revision.equals(region(0)) ? Domain.GROUND : Domain.VOLUME));
            refusedWindow(Status.INVALID,
                          ()
                              -> route.refineSource(0, physical, new InDomain(Domain.GROUND, mixed),
                                                    fixture.world));
            require(fixture.loads == 2 && fixture.world.residentBytes() == 0,
                    "rejecting the second region releases the first region's storage");
            expect(IllegalStateException.class, fixture.borrowed::remainingWork);
            try (var result = route.refineSource(0, physical, mixed, fixture.world)) {
                ready(BoundPlan.nativeValue(result.plan()));
                require(fixture.loads == 4,
                        "the same guide accepts two independently tagged regions");
            }
            require(fixture.world.residentBytes() == 0, "mixed typed window releases both regions");
        }
    }

    private record SourceSelectionCase(String key, Revision model, double distance, double duration,
                                       Status expected) {}

    private static void profiledSourceProvider() {
        var model = new Revision(4, 1);
        var window = new Revision(1922, 1);
        try (var fixture = new Fixture(); var route = localSourceGuide();
             var plain = fixture.selectedProfile();
             var selected = sourceProfile("host", model, 1, 1);
             var narrowDomain = sourceProfile("host", model, 1, 1, Domain.GROUND)) {
            RegionalRefinement.ProfiledSourceProvider provider = fixture::loadSource;
            long before = route.report().work();
            refusedWindow(
                Status.UNSUPPORTED,
                ()
                    -> route.refineSource(0, physicalWindow(fixture, selected, window, BYTES),
                                          fixture::loadSource, fixture.world));
            for (var incompatible : List.of(plain, narrowDomain))
                refusedWindow(Status.UNSUPPORTED,
                              ()
                                  -> route.refineSource(
                                      0, physicalWindow(fixture, incompatible, window, BYTES),
                                      provider, fixture.world));
            require(fixture.loads == 0 && route.report().work() == before,
                    "provider role and routing domain are checked before lookup or loading");

            for (var scenario :
                 List.of(new SourceSelectionCase("missing", model, 1, 1, Status.UNSUPPORTED),
                         new SourceSelectionCase("host", new Revision(4, 2), 1, 1, Status.STALE),
                         new SourceSelectionCase("host", model, .5, 1, Status.UNSUPPORTED),
                         new SourceSelectionCase("host", model, 1, .5, Status.UNSUPPORTED))) {
                try (var profile = sourceProfile(scenario.key(), scenario.model(),
                                                 scenario.distance(), scenario.duration());
                     var result =
                         route.refineSource(0, physicalWindow(fixture, profile, window, BYTES),
                                            provider, fixture.world)) {
                    var plan = BoundPlan.nativeValue(result.plan());
                    require(plan.advance(1024).status() == scenario.expected() &&
                                plan.sequence().isEmpty(),
                            "profile disallows the requested key, revision or envelope " +
                                scenario + ": " + plan.report());
                }
                require(fixture.world.residentBytes() == 0, "denied source releases its window");
            }

            try (var result =
                     route.refineSource(0, physicalWindow(fixture, selected, window, BYTES),
                                        provider, fixture.world)) {
                selected.close();
                fixture.models.close();
                route.close();
                var plan = BoundPlan.nativeValue(result.plan());
                ready(plan);
                followProfiledSource(fixture, plan);
            }
        }
    }

    private static void profiledSourceRepair() {
        var window = new Revision(1923, 1);
        var input =
            new RegionalRoute.Input(TOPOLOGY, 0, 1, BODY, SearchStrategy.A_STAR, true,
                                    new RegionalRoute.Limits(WORK, 32, 64, BYTES, 2, 128, BYTES));
        try (var fixture = new Fixture();
             var selected = sourceProfile("host", new Revision(4, 1), 1, 1, Domain.VOLUME)) {
            var settings = RegionalRoute.RepairSettings.forProfile(
                new Revision(1924, 1), physicalWindow(fixture, selected, window, BYTES), 2, BYTES);
            try (var route = RegionalRoute.openRepair(input, new SourceGuideHost(1, 0, 0, 2),
                                                      settings, fixture.world)) {
                selected.close();
                require(route.advance(32).status() == Status.READY, "selected repair has a guide");
                long before = route.report().work();
                refusedWindow(Status.UNSUPPORTED,
                              () -> route.refineRepairSource(0, window, fixture::loadSource));
                ProfiledSourceProvider provider = fixture::loadSource;
                refusedWindow(Status.UNSUPPORTED,
                              ()
                                  -> route.refineRepairSource(
                                      0, window, new InDomain(Domain.GROUND, provider)));
                require(fixture.loads == 0 && route.report().work() == before,
                        "repair checks provider role and domain before lookup");
                try (var result = route.refineRepairSource(0, window,
                                                           new InDomain(Domain.VOLUME, provider))) {
                    fixture.models.close();
                    expect(IllegalStateException.class, route::close);
                    var plan = BoundPlan.nativeValue(result.plan());
                    ready(plan);
                    route.close();
                    followProfiledSource(fixture, plan);
                }
            }
        }
    }

    private static void followProfiledSource(Fixture fixture, NativePlan plan) {
        require(plan.sequence().orElseThrow().phases() == 2,
                "the retained profile permits the two one-unit transitions");
        admit(plan);
        var driver = driver();
        JniExecutionContract.finish(plan, driver);
        require(driver.current.state().position().x() == 2 && fixture.world.residentBytes() == 0,
                "the selected source reaches its real goal and releases detail");
    }

    static RegionalRoute sourceGuide(long goal) {
        return sourceGuide(new SourceGuideHost(goal, 1, 1, 0));
    }

    static RegionalRoute localSourceGuide() { return sourceGuide(new SourceGuideHost(1, 0, 0, 2)); }

    private record SourceGuideHost(long goal, int regionStride, long departure, long finalAnchor,
                                   RegionalRouteContract.Host transitions,
                                   RegionalMovementReference selectedPort)
        implements RegionalRoute.Host {
        SourceGuideHost(long goal, int regionStride, long departure, long finalAnchor) {
            this(goal, regionStride, departure, finalAnchor, null);
        }
        SourceGuideHost(long goal, int regionStride, long departure, long finalAnchor,
                        RegionalMovementReference selectedPort) {
            this(goal, regionStride, departure, finalAnchor,
                 new RegionalRouteContract.Host(false, false, 0, goal), selectedPort);
        }
        @Override
        public RegionalRoute.Evaluation evaluate(long state, long work) {
            return transitions.evaluate(state, work);
        }
        @Override
        public RegionalRoute.Expansion expand(long state, long capacity, long work) {
            return transitions.expand(state, capacity, work);
        }
        @Override
        public RegionalRoute.AnchorLookup anchor(long state, long work) {
            return new RegionalRoute.AnchorLookup(
                Status.READY,
                new RegionalRoute.Anchor(region(Math.toIntExact(state * regionStride)),
                                         state == goal ? finalAnchor : 0),
                1);
        }
        @Override
        public RegionalRoute.PortLookup port(long from, long target, long action, long work) {
            if (regionStride == 0)
                return new RegionalRoute.PortLookup(Status.READY, Optional.empty(), 1);
            var declared = transitions.port(from, target, action, work);
            var movement = declared.port().orElseThrow().movement();
            if (selectedPort != null)
                return RegionalRoute.PortLookup.selected(
                    new RegionalRoute.CataloguePort(departure, 0, selectedPort,
                                                    movement.duration()),
                    declared.work());
            return new RegionalRoute.PortLookup(
                declared.status(), Optional.of(new RegionalRoute.Port(departure, 0, movement)),
                declared.work());
        }
    }

    private static RegionalRoute sourceGuide(SourceGuideHost host) {
        var input =
            new RegionalRoute.Input(TOPOLOGY, 0, host.goal(), BODY, SearchStrategy.A_STAR, true,
                                    new RegionalRoute.Limits(WORK, 32, 64, BYTES, 2, 128, BYTES));
        var route = RegionalRoute.open(input, host);
        try {
            require(route.advance(32).status() == Status.READY,
                    "found the source-backed itinerary");
            return route;
        } catch (RuntimeException | Error failure) {
            route.close();
            throw failure;
        }
    }

    private static void declaredProvider() {
        long goal = 1;
        long transfer = 3 * 88 + 2 * 104;
        var input = new RegionalRoute.Input(TOPOLOGY, 0, goal, BODY, SearchStrategy.A_STAR, true,
                                             new RegionalRoute.Limits(WORK, 32, 64, BYTES, 2, 128,
                                                                      BYTES));
        var window = new Revision(1900, 1);
        var reads = new AtomicInteger();
        try (var f = new Fixture();
             var profile = BoundProfile.adopt(f.profile.share(BYTES).profile().orElseThrow());
             var route =
                 RegionalRoute.open(input, new RegionalRouteContract.Host(false, false, 0, goal))) {
            require(route.advance(32).status() == Status.READY, "guide ready for declared detail");
            var exact = physicalWindow(f, profile, window, transfer);
            refusedWindow(
                Status.MEMORY_LIMIT,
                ()
                    -> route.refineInWorld(0, physicalWindow(f, profile, window, transfer - 1),
                                           (revision, bytes, work)
                                               -> {
                                               require(bytes == transfer - 1 && work > 0,
                                                       "provider sees the real transfer cap");
                                               return declaredRegion(revision, true, true, reads);
                                           },
                                           f.world));
            require(reads.get() == 0,
                    "one byte under the transfer cap refuses before reading rows");
            refusedWindow(Status.STALE,
                          ()
                              -> route.refineInWorld(
                                  0, exact,
                                  (revision, bytes, work)
                                      -> declaredRegion(new Revision(revision.identity(),
                                                                     revision.revision() + 1),
                                                        true, true, reads),
                                  f.world));
            require(reads.get() == 0, "a stale revision is refused before transfer");
            var failure = new IllegalStateException("declared provider");
            var failed =
                refusedWindow(Status.CALLBACK_FAILURE,
                              () -> route.refineInWorld(0, exact, (revision, bytes, work) -> {
                                  throw failure;
                              }, f.world));
            require(failed.getCause() == failure,
                    "declared provider preserves the callback exception");
            var polluted = refusedWindow(
                Status.CALLBACK_FAILURE,
                ()
                    -> route.refineInWorld(
                        0, exact,
                        (revision, bytes, work) -> pollutedRegion(revision, reads), f.world));
            require(polluted.getCause() instanceof ClassCastException,
                    "erased list elements must be checked before reading their fields");
            for (boolean complete : List.of(true, false)) {
                try (var empty = route.refineInWorld(
                         0, exact,
                         (revision, bytes, work)
                             -> declaredRegion(revision, complete, false, reads),
                         f.world)) {
                    var plan = empty.plan();
                    var report = plan.report();
                    for (int i = 0; i < 32 && report.status() == Status.PLANNING; i++)
                        report = plan.advance(1024);
                    require(report.status() == (complete ? Status.NO_PATH : Status.MISSING_DATA),
                            "physical exhaustion preserves graph completeness " + report);
                }
            }
            reads.set(0);
            try (var built = route.refineInWorld(0, exact,
                                                 (revision, bytes, work)
                                                     -> declaredRegion(revision, true, true, reads),
                                                 f.world)) {
                require(built.finalStep() && reads.get() == 10 && built.detailResidentBytes() > 0,
                        "exact transfer cap reads each row once in each region " + built);
                route.close();
                var plan = BoundPlan.nativeValue(built.plan());
                ready(plan);
                var sequence = plan.sequence().orElseThrow();
                require(sequence.initial().equals(JniMovementSourceContract.state(0)) &&
                            sequence.terminal().equals(JniMovementSourceContract.state(2)) &&
                            reads.get() == 10,
                        "native preparation retains models after loading and route retirement");
                admit(plan);
            }
        }
    }
    private static RegionalGeometry.Load geometryRegion(Revision revision, DetailKind kind,
                                                         Runnable callback, boolean rotate) {
        var original = RegionalRouteContract.nativeRegion(revision, kind);
        var region = original.region();
        var source = switch (region.source()) {
            case RegionalGeometry.Ground ground -> new RegionalGeometry.Ground(
                ground.mesh(), ground.anchors(), ground.moves(), ground.edgeSpacing(),
                ground.projectionDistance(), ground.limits(), (polygon, point, work) -> {
                    callback.run();
                    return ground.sampler().sample(polygon, point, work);
                });
            case RegionalGeometry.Volume volume -> new RegionalGeometry.Volume(
                volume.domain(), volume.entry(), volume.exit(), volume.variants(), volume.moves(),
                volume.limits(), (bounds, work) -> {
                    callback.run();
                    return volume.classifier().classify(bounds, work);
                });
        };
        var placement = rotate
            ? Optional.of(new PlacementRotation(new Rotation.Cardinal(
                Rotation.Axis.POSITIVE_X, Rotation.Axis.POSITIVE_Z, Rotation.Axis.NEGATIVE_Y), 0, 0))
            : region.rotation();
        var translation = rotate ? new Vec3(region.translation().x(), 1, 0) : region.translation();
        return new RegionalGeometry.Load(original.status(), new RegionalGeometry.Region(
            region.revision(), region.bounds(), translation, placement, source), original.work());
    }

    private static void geometryProvider() {
        var limits = new RegionalRoute.Limits(WORK, 32, 64, BYTES, 2, 128, BYTES);
        var input = new RegionalRoute.Input(TOPOLOGY, 0, 1, BODY, SearchStrategy.A_STAR, true, limits);
        var window = new Revision(1901, 1);
        for (var first : List.of(DetailKind.GROUND, DetailKind.VOLUME)) {
            long transfer = first == DetailKind.GROUND ? 2 * 72 + 2 * 72 + 96 : 32 + 104;
            var geometryCalls = new AtomicInteger();
            var injected = new IllegalStateException("regional geometry " + first);
            try (var f = new Fixture();
                 var profile = BoundProfile.adopt(f.profile.share(BYTES).profile().orElseThrow());
                 var route = RegionalRoute.open(
                     input, new RegionalRouteContract.Host(false, false, 0, 1))) {
                require(route.advance(32).status() == Status.READY,
                        "guide ready for regional geometry");
                var exact = physicalWindow(f, profile, window, transfer);
                refusedWindow(Status.MEMORY_LIMIT,
                              ()
                                  -> route.refineGeometry(
                                      0, physicalWindow(f, profile, window, transfer - 1),
                                      (revision, bytes, work)
                                          -> geometryRegion(revision, first,
                                                            geometryCalls::incrementAndGet, false),
                                      f.world));
                require(geometryCalls.get() == 0,
                        "one byte below the geometry transfer cap refuses before host geometry");
                refusedWindow(
                    Status.WORK_LIMIT,
                    () -> route.refineGeometry(0, exact, (revision, bytes, work) -> {
                        var loaded = geometryRegion(revision, first, geometryCalls::incrementAndGet, false);
                        return new RegionalGeometry.Load(loaded.status(), loaded.region(), work + 1);
                    }, f.world));
                require(geometryCalls.get() == 0,
                        "the provider cannot replenish the preparation grant");
                var failed = refusedWindow(
                    Status.CALLBACK_FAILURE,
                    ()
                        -> route.refineGeometry(
                            0, exact,
                            (revision, bytes, work) -> geometryRegion(revision, first, () -> {
                                throw injected;
                            }, false), f.world));
                require(failed.getCause() == injected,
                        "geometry preserves the original sampler/classifier exception");
                for (var last : first == DetailKind.GROUND ? List.of(first, DetailKind.VOLUME) : List.of(first)) {
                    geometryCalls.set(0);
                    try (var built = route.refineGeometry(
                             0, exact,
                             (revision, bytes, work)
                                 -> geometryRegion(
                                     revision, revision.equals(region(0)) ? first : last,
                                     geometryCalls::incrementAndGet,
                                     last == DetailKind.VOLUME && revision.equals(region(1))),
                             f.world)) {
                        require(built.finalStep() && built.detailResidentBytes() > 0 &&
                                    built.detailPeakBytes() >= built.detailResidentBytes() &&
                                    geometryCalls.get() > 0,
                                "prepared geometry uses the window quota " + built);
                        var plan = BoundPlan.nativeValue(built.plan());
                        int calls = geometryCalls.get();
                        ready(plan);
                        var sequence = plan.sequence().orElseThrow();
                        var terminal = sequence.terminal();
                        var expected = RegionalRouteContract.tileState(2.5, last);
                        require(sequence.initial().equals(RegionalRouteContract.tileState(.5, first)) &&
                                    terminal.position().equals(expected.position()) &&
                                    terminal.velocity().x() == 0 && terminal.velocity().y() == 0 &&
                                    terminal.velocity().z() == 0 && terminal.support().equals(expected.support()) &&
                                    terminal.hostState() == expected.hostState() &&
                                    geometryCalls.get() == calls,
                                "geometry callbacks end at acquisition; placement uses the common frame "
                                    + first + " -> " + last + ": " + sequence.initial() + " -> "
                                    + sequence.terminal() + ", callbacks " + calls + " -> " + geometryCalls.get());
                        admit(plan);
                    }
                }
            }
        }
    }
    private static NativeRegionalWorld.RouteBuild
    fromRegionalStop(Fixture f, NativeRegionalRouteQuery route, NavigationProfile profile,
                     Departure departure, DetailKind kind, AtomicInteger loads) {
        var input = physicalWindow(f, profile, new Revision(1902, 1), BYTES);
        if (kind == DetailKind.DECLARED) {
            return f.world.refinePhysical(route, 0, input, (revision, bytes, work) -> {
                loads.incrementAndGet();
                return stationaryDeclaredRegion(revision);
            }, null, departure);
        }
        return f.world.refinePhysical(route, 0, input, null, (revision, bytes, work) -> {
            loads.incrementAndGet();
            return RegionalRouteContract.nativeRegion(revision, kind);
        }, departure);
    }

    private static RegionalRefinement.Load stationaryDeclaredRegion(Revision revision) {
        return declaredRegion(revision, true, true, new AtomicInteger(),
            x -> new State(new Vec3(x, 0, 0), new Vec3(0, 0, 0), OptionalLong.empty(), 8));
    }

    private static NativeRegionalRouteQuery restartGuide(Revision topology, long goal) {
        var limits = new RegionalRoute.Limits(WORK, 32, 64, BYTES, 2, 128, BYTES);
        var input = new RegionalRoute.Input(topology, 0, goal, BODY, SearchStrategy.A_STAR, true, limits);
        var route = NativeRegionalRouteQuery
            .open(input, new RegionalRouteContract.Host(false, false, 0, goal)).query().orElseThrow();
        if (route.advance(32).search().status() != SearchQuery.Phase.FOUND) {
            route.close();
            throw new AssertionError("regional restart guide must be ready");
        }
        return route;
    }

    private static void regionalStopRestart() {
        for (var kind : List.of(DetailKind.DECLARED, DetailKind.VOLUME)) {
            boolean geometry = kind == DetailKind.VOLUME;
            var loads = new AtomicInteger();
            var topology = new Revision(TOPOLOGY.identity(), TOPOLOGY.revision() + 1);
            try (var f = new Fixture();
                 var physical = BoundProfile.adopt(f.profile.share(BYTES).profile().orElseThrow());
                 var original = restartGuide(TOPOLOGY, 1); var route = restartGuide(topology, 1);
                 var wrong = restartGuide(topology, 2)) {
                var firstWindow = physicalWindow(f, physical, new Revision(2000, 1), BYTES);
                var first = f.world.refinePhysical(
                    original, 0, firstWindow,
                    geometry ? null : (revision, bytes, work)
                        -> stationaryDeclaredRegion(revision),
                    geometry ? (revision, bytes, work)
                                   -> RegionalRouteContract.nativeRegion(revision, kind)
                             : null,
                    null);
                var preparation = first.preparation().orElseThrow();
                try (var previous = preparation.plan().orElseThrow()) {
                    ready(previous);
                    var initial = previous.sequence().orElseThrow().initial();
                    admit(previous);
                    var driver = new ExecutionDriver(BODY, WORLD, initial);
                    JniExecutionContract.begin(previous, driver);
                    if (geometry)
                        settle(previous, driver, JniExecutionContract.command(previous.propose(driver.current, .25)));
                    previous.requestInterruption();
                    var interruption = JniExecutionContract.command(previous.propose(driver.current, .25));
                    var pending = fromRegionalStop(f, route, physical,
                                                   new Departure(BoundExecution.view(previous),
                                                                 driver.current, Optional.empty()),
                                                   kind, loads);
                    require(pending.lookupStatus() == Status.AUTHORITY_UNRESOLVED && loads.get() == 0 &&
                                pending.lookupWork() == 0,
                            "pending interrupt invokes neither the guide nor the provider");
                    settle(previous, driver, interruption);
                    var previousView = BoundExecution.view(previous);
                    var stopped = previous.regionalStop().orElseThrow().observation();
                    require(stopped.equals(driver.current) && previous.regionalResidentBytes() == 0,
                            "actual applied stop retires the old window");
                    var departure = new Departure(previousView, stopped, Optional.empty());
                    var redirected = fromRegionalStop(f, wrong, physical, departure, kind, loads);
                    require(redirected.lookupStatus() == Status.INVALID && loads.get() == 0,
                            "a stop to one abstract goal cannot authorize changing destination");

                    if (geometry) {
                        require(!stopped.state().equals(initial), "use a real off-anchor stop");
                        var unconnected =
                            fromRegionalStop(f, route, physical, departure, kind, loads);
                        require(unconnected.preparation().orElseThrow().report().status() == Status.UNSUPPORTED,
                                "the stop state is never snapped to the anchor " + unconnected);
                        loads.set(0);
                        driver.revise();
                        f.host.revision = driver.current.source();
                        var stale = fromRegionalStop(
                            f, route, physical,
                            new Departure(previousView, driver.current, Optional.empty()), kind,
                            loads);
                        require(stale.preparation().orElseThrow().report().status() == Status.STALE &&
                                    loads.get() == 0,
                                "a world edit requires a connector before the region can load");
                    }
                    var model = new Revision(2001, 1);
                    var connection = geometry ? Optional.of(new CubicMovement(model, 20, 100, 100, 10,
                        0, 1, 2, 1, 3, MovementMetric.SPATIAL, Contact.ENDPOINT_SUPPORT,
                        EndpointSupport.FORBIDDEN)) : Optional.<CubicMovement>empty();
                    var resumed = fromRegionalStop(
                        f, route, physical, new Departure(previousView, driver.current, connection),
                        kind, loads);
                    var build = resumed.preparation().orElseThrow();
                    try (var next = build.plan().orElseThrow(
                             () -> new AssertionError("restart " + kind + " from " + stopped + ": " + build.report()))) {
                        route.close();
                        previous.close();
                        ready(next);
                        require(next.sequence().orElseThrow().initial().equals(driver.current.state()) &&
                                    (!geometry || next.phase(0).orElseThrow().candidate().phase().model().equals(model)),
                                "native sequence retains the stopped observation and the validated connector");
                        var admitted = next.admit(new Revision(EXECUTION.identity() + 1, 1));
                        require(admitted.committed(), "new execution borrows the observation, not the authority");
                        JniExecutionContract.begin(next, driver);
                        JniExecutionContract.stop(next, driver);
                        require(next.regionalStop().orElseThrow().destination() == 1,
                                "the next observed stop still retains the original destination");
                    }
                }
            }
        }
    }

    private static RegionalRoute sourceRestartGuide(Fixture fixture,
                                                    RegionalRefinement.Profiled physical,
                                                    Revision topology, SourceGuideHost host,
                                                    boolean repair) {
        var input = new RegionalRoute.Input(
            topology, 0, host.goal(), BODY, SearchStrategy.A_STAR, true,
            new RegionalRoute.Limits(physical.windowLimits().work(), 32, 64, BYTES, 2, 128, BYTES));
        var route = repair ? RegionalRoute.openRepair(input, host,
                                                      RegionalRoute.RepairSettings.forProfile(
                                                          physical.window(), physical, 2, BYTES),
                                                      fixture.world)
                           : RegionalRoute.open(input, host);
        try {
            require(route.advance(32).status() == Status.READY, "source restart guide is ready");
            return route;
        } catch (RuntimeException | Error failure) {
            route.close();
            throw failure;
        }
    }

    private static RegionalRefinement.Result
    resumeSource(Fixture fixture, RegionalRoute route, RegionalRefinement.Profiled physical,
                 RegionalRefinement.SourceProvider provider, Departure departure, boolean repair) {
        return repair ? route.refineRepairSourceFromStop(0, physical.window(), provider, departure)
                      : route.refineSourceFromStop(physical, provider, fixture.world, departure);
    }

    private static void exhaustedSourceRestart(Fixture fixture, RegionalRefinement.Profiled input,
                                               Revision topology, SourceGuideHost host,
                                               RegionalRefinement.SourceProvider provider,
                                               Departure departure, int before) {
        long grant;
        try (var measured = sourceRestartGuide(fixture, input, topology, host, true)) {
            require(measured.copyPath().status() == Status.READY, "measure guide and path work");
            grant = measured.report().work();
        }
        var physical = new RegionalRefinement.Profiled(
            input.world(), input.window(), input.gravity(), input.profile(),
            new RegionalRefinement.WindowLimits(grant, LOOKUP_BYTES, BYTES, BYTES));
        try (var limited = sourceRestartGuide(fixture, physical, topology, host, true)) {
            require(limited.copyPath().status() == Status.READY && limited.report().work() == grant,
                    "consume the complete shared grant on this guide");
            var refusal = refusedWindow(
                Status.WORK_LIMIT,
                () -> resumeSource(fixture, limited, physical, provider, departure, true));
            require(fixture.loads == before && limited.report().work() == grant &&
                        refusal.report().work() == grant,
                    "a restart cannot renew a guide's exhausted work");
        }
    }

    private static void
    rejectProfiledConnector(Departure accepted,
                            Function<Departure, RegionalRefinement.Result> open) {
        var connector = accepted.catalogueConnector().orElseThrow();
        var model = connector.movement().model();
        var stale = new RegionalMovementReference(
            connector.movement().key(), new Revision(model.identity(), model.revision() + 1));
        var unknown = new RegionalMovementReference("unknown", model);
        refusedWindow(
            Status.STALE,
            ()
                -> open.apply(Departure.selected(accepted.previous(), accepted.observation(), stale,
                                                 connector.duration())));
        refusedWindow(
            Status.UNSUPPORTED,
            ()
                -> open.apply(Departure.selected(accepted.previous(), accepted.observation(),
                                                 unknown, connector.duration())));
        refusedWindow(
            Status.UNSUPPORTED,
            ()
                -> open.apply(Departure.selected(accepted.previous(), accepted.observation(),
                                                 connector.movement(), 1)));
    }

    private static void sourceStopRestart(boolean profiled) {
        var connectorModel = new Revision(2212, 1);
        var sourceModel = new Revision(4, 1);
        var returnMove = new RegionalMovementReference("return", connectorModel);
        var portMove = new RegionalMovementReference("crossing", new Revision(2213, 1));
        var port = profiled ? portMove : null;
        var host = new SourceGuideHost(1, 1, 1, 0, port);
        for (boolean repair : List.of(false, true)) {
            try (var fixture = new Fixture(BYTES, true);
                 var profile = profiled
                                   ? sourceProfile(List.of(
                                         sourceChoice("host", sourceModel, 1, 1),
                                         sourceChoice(returnMove.key(), returnMove.model(), 1, 2),
                                         sourceChoice(portMove.key(), portMove.model(), 1, 2)))
                                   : fixture.selectedProfile()) {
                RegionalRefinement.SourceProvider provider =
                    profiled ? (RegionalRefinement.ProfiledSourceProvider)fixture::loadSource
                             : fixture::loadSource;
                var physical = physicalWindow(fixture, profile, new Revision(2210, 1), BYTES);
                try (var original = sourceRestartGuide(fixture, physical, TOPOLOGY, host, repair);
                     var first =
                         repair ? original.refineRepairSource(0, physical.window(), provider)
                                : original.refineSource(0, physical, provider, fixture.world)) {
                    var previous = BoundPlan.nativeValue(first.plan());
                    ready(previous);
                    admit(previous);
                    var driver = driver();
                    JniExecutionContract.begin(previous, driver);
                    settle(previous, driver,
                           JniExecutionContract.command(previous.propose(driver.current, .25)));
                    previous.requestInterruption();
                    var interruption =
                        JniExecutionContract.command(previous.propose(driver.current, .25));
                    var execution = BoundExecution.view(previous);
                    var pending = new Departure(execution, driver.current, Optional.empty());
                    int loaded = fixture.loads;
                    long spent = original.report().work();
                    refusedWindow(
                        Status.AUTHORITY_UNRESOLVED,
                        () -> resumeSource(fixture, original, physical, provider, pending, repair));
                    require(fixture.loads == loaded && original.report().work() == spent,
                            "unconfirmed stop prevents provider and guide work");
                    settle(previous, driver, interruption);
                    var stopped = previous.regionalStop().orElseThrow();
                    require(stopped.observation().equals(driver.current) &&
                                stopped.observation().state().position().x() > 0 &&
                                stopped.destination() == host.goal() &&
                                previous.regionalResidentBytes() == 0,
                            "the applied stop is off the anchor and retires the old detail");
                    original.close();
                    driver.revise();
                    fixture.host.revision = driver.current.source();
                    var topology = new Revision(TOPOLOGY.identity(), TOPOLOGY.revision() + 1);
                    var resume = physicalWindow(fixture, profile, new Revision(2210, 2), BYTES);
                    var connector = new CubicMovement(
                        connectorModel, 20, 100, 100, 10, 0, 1, 2, 1, 3, MovementMetric.SPATIAL,
                        Contact.ENDPOINT_SUPPORT, EndpointSupport.FORBIDDEN);
                    var departure =
                        profiled ? Departure.selected(execution, driver.current, returnMove, 2)
                                 : new Departure(execution, driver.current, Optional.of(connector));
                    try (var route = sourceRestartGuide(fixture, resume, topology, host, repair);
                         var wrongGoal =
                             sourceRestartGuide(fixture, resume, topology,
                                                new SourceGuideHost(2, 1, 1, 0, port), repair)) {
                        Function<Departure, RegionalRefinement.Result> restart =
                            value -> resumeSource(fixture, route, resume, provider, value, repair);
                        refusedWindow(Status.INVALID,
                                      ()
                                          -> resumeSource(fixture, wrongGoal, resume, provider,
                                                          departure, repair));
                        var noConnector =
                            new Departure(execution, driver.current, Optional.empty());
                        refusedWindow(Status.STALE, () -> restart.apply(noConnector));
                        if (profiled) {
                            rejectProfiledConnector(departure, restart);
                            var stalePort = new RegionalMovementReference(
                                portMove.key(), new Revision(portMove.model().identity(),
                                                             portMove.model().revision() + 1));
                            try (var stale = sourceRestartGuide(
                                     fixture, resume, topology,
                                     new SourceGuideHost(1, 1, 1, 0, stalePort), repair)) {
                                refusedWindow(Status.STALE,
                                              ()
                                                  -> resumeSource(fixture, stale, resume, provider,
                                                                  departure, repair));
                            }
                            var noTransfer = physicalWindow(fixture, profile, resume.window(), 0);
                            try (var limited = sourceRestartGuide(fixture, noTransfer, topology,
                                                                  host, repair)) {
                                refusedWindow(Status.MEMORY_LIMIT,
                                              ()
                                                  -> resumeSource(fixture, limited, noTransfer,
                                                                  provider, departure, repair));
                            }
                        }
                        if (repair) {
                            refusedWindow(Status.INVALID,
                                          ()
                                              -> route.refineRepairSourceFromStop(
                                                  1, resume.window(), provider, departure));
                            exhaustedSourceRestart(fixture, resume, topology, host, provider,
                                                   departure, loaded);
                        }
                        require(fixture.loads == loaded &&
                                    previous.regionalStop().orElseThrow().equals(stopped),
                                "refusals preserve the stop and load no detail");
                        try (var next = restart.apply(departure)) {
                            var plan = BoundPlan.nativeValue(next.plan());
                            ready(plan);
                            require(
                                next.finalStep() &&
                                    plan.phase(0).orElseThrow().candidate().phase().model().equals(
                                        connectorModel) &&
                                    plan.sequence().orElseThrow().initial().equals(
                                        driver.current.state()),
                                "the first phase realizes the connector from the observed stop");
                            if (profiled)
                                require(plan.sequence().orElseThrow().phases() == 3 &&
                                            plan.phase(1)
                                                .orElseThrow()
                                                .candidate()
                                                .phase()
                                                .model()
                                                .equals(sourceModel) &&
                                            plan.phase(2)
                                                .orElseThrow()
                                                .candidate()
                                                .phase()
                                                .model()
                                                .equals(portMove.model()),
                                        "source transition and port use the selected models");
                            var admitted = plan.admit(new Revision(EXECUTION.identity() + 1, 1));
                            require(admitted.committed(),
                                    "a new authority admits the resumed window");
                            route.close();
                            JniExecutionContract.finish(plan, driver);
                            require(driver.current.state().position().x() == 2 &&
                                        plan.regionalResidentBytes() == 0 &&
                                        fixture.loads == loaded + 2,
                                    "source restart reaches the original goal and releases detail");
                        }
                    }
                }
            }
        }
    }
    private static void composition() {
        guideComposition();
        try (var fixture = new Fixture(); var profile = fixture.selectedProfile();
             var route = localSourceGuide(); var window = fixture.sourceWindow(route, profile, 0)) {
            var plan = BoundPlan.nativeValue(window.plan());
            require(fixture.loads == 1 && plan.regionalResidentBytes() > 0,
                    "one actual region window");
            ready(plan);
            require(plan.sequence().orElseThrow().phases() == 2, "two actual phases");
            admit(plan);
            var driver = driver();
            JniExecutionContract.finish(plan, driver);
            require(driver.current.state().position().x() == 2 &&
                        fixture.world.residentBytes() == 0,
                    "actual local journey releases regional payload");
        }
        try (var fixture = new Fixture(); var profile = fixture.selectedProfile();
             var route = sourceGuide(new SourceGuideHost(1, 2, 2, 2));
             var window = fixture.sourceWindow(route, profile, 0)) {
            var plan = BoundPlan.nativeValue(window.plan());
            require(fixture.loads == 2, "only the two selected regions are acquired");
            route.close();
            fixture.retireInputs();
            ready(plan);
            require(plan.sequence().orElseThrow().phases() == 5,
                    "native port joins two real sources");
            admit(plan);
            var driver = driver();
            JniExecutionContract.finish(plan, driver);
            require(driver.current.state().position().x() == 6,
                    "cross region model applied physically");
        }
    }
    private static void contracts() {
        guideContracts();
        try (var fixture = new Fixture(BYTES, true); var profile = fixture.selectedProfile();
             var route = localSourceGuide()) {
            var input = physicalWindow(fixture, profile, new Revision(300, 1), BYTES);
            fixture.host.revision = new Revision(WORLD.identity(), WORLD.revision() + 1);
            long spent = route.report().work();
            refusedWindow(Status.STALE,
                          () -> route.refineSource(0, input, fixture::loadSource, fixture.world));
            require(fixture.loads == 0 && route.report().work() == spent,
                    "stale live metadata refuses before lookup or detail loading");
            var cause = new IllegalStateException("live world metadata unavailable");
            fixture.host.metadataError = cause;
            try (var result = route.refineSource(0, input, fixture::loadSource, fixture.world)) {
                throw new AssertionError("accepted a failed metadata callback");
            } catch (IllegalStateException failure) {
                require(failure == cause && fixture.loads == 0 &&
                            fixture.world.residentBytes() == 0,
                        "live world callback preserves its cause before any detail is acquired");
            }
        }
        try (var fixture = new Fixture(); var profile = fixture.selectedProfile();
             var route = sourceGuide(new SourceGuideHost(1, 0, 0, Long.MIN_VALUE))) {
            refusedWindow(Status.NUMERIC_RANGE, () -> fixture.sourceWindow(route, profile, 0));
            require(fixture.loads == 0,
                    "joined IDs outside the native bit domain refuse before loading");
        }
        try (var first = new Fixture(); var other = new Fixture();
             var profile = first.selectedProfile(); var route = sourceGuide(2);
             var initial = first.sourceWindow(route, profile, 0);
             var next = other.sourceWindow(route, profile, 1)) {
            var plan = BoundPlan.nativeValue(initial.plan());
            var successor = BoundPlan.nativeValue(next.plan());
            ready(plan);
            ready(successor);
            admit(plan);
            require(plan.stageRegional(successor, new Revision(899, 1), BYTES) ==
                            MovementStatus.INVALID_INPUT &&
                        successor.sequence().isPresent() && plan.pending().command().isEmpty(),
                    "equal world revisions do not manufacture native world identity");
        }
        for (String failure : List.of("missing", "stale", "world")) {
            try (var fixture = new Fixture(); var profile = fixture.selectedProfile();
                 var route = localSourceGuide()) {
                fixture.missing = failure.equals("missing");
                fixture.stale = failure.equals("stale");
                fixture.changeWorld = failure.equals("world");
                var expected = fixture.missing ? Status.MISSING_DATA : Status.STALE;
                refusedWindow(expected, () -> fixture.sourceWindow(route, profile, 0));
                require(fixture.loads == 1 && fixture.world.residentBytes() == 0,
                        "a refused source leaves no regional payload");
            }
        }
        try (var fixture = new Fixture(); var profile = fixture.selectedProfile();
             var route = localSourceGuide()) {
            fixture.host.blocked = true;
            try (var window = fixture.sourceWindow(route, profile, 0)) {
                var plan = BoundPlan.nativeValue(window.plan());
                require(plan.advance(1024).status() != Status.READY && plan.sequence().isEmpty(),
                        "collision cannot become preparation");
            }
            require(fixture.world.residentBytes() == 0, "collision releases regional payload");
        }
        try (var fixture = new Fixture(); var profile = fixture.selectedProfile();
             var route = localSourceGuide(); var window = fixture.sourceWindow(route, profile, 0)) {
            var plan = BoundPlan.nativeValue(window.plan());
            expect(IllegalStateException.class,
                   () -> plan.stageRegional(plan, new Revision(800, 1), BYTES));
            require(plan.regionalFrontier().isEmpty(), "no fabricated frontier before authority");
            plan.cancel();
            require(plan.advance(1).status() == Status.CANCELLED, "cancelled actual planner");
        }
    }
    /** Same real incoming plan, borrowed by a local-phase owner without a regional frontier. */
    static void rejectNonregionalStage(NativeExecution.Owner owner) {
        try (var fixture = new Fixture(); var profile = fixture.selectedProfile();
             var route = sourceGuide(2); var next = fixture.sourceWindow(route, profile, 1)) {
            var successor = BoundPlan.nativeValue(next.plan());
            ready(successor);
            var before = owner.execution();
            require(
                owner.stageRegional(successor, new Revision(899, 1), BYTES) !=
                        MovementStatus.READY &&
                    successor.sequence().isPresent() && owner.execution().equals(before),
                "local phase refuses staging through the actual kernel, leaving both owners intact");
        }
    }
    static void rejectSessionStage(NativeExecution.Owner owner) {
        try (var fixture = new Fixture(); var profile = fixture.selectedProfile();
             var route = sourceGuide(2); var next = fixture.sourceWindow(route, profile, 1)) {
            var successor = BoundPlan.nativeValue(next.plan());
            ready(successor);
            try {
                owner.stageRegional(successor, new Revision(899, 1), BYTES);
                throw new AssertionError("Session cannot acquire a regional window");
            } catch (ExecutionException failure) {
                require(failure.status() == Status.INVALID && successor.sequence().isPresent(),
                        "session role rejection leaves the real incoming window unconsumed");
            }
        }
    }
    static void requireRetainedWorld(RegionalWorld world) {
        long resident = world.residentBytes();
        try {
            world.close();
            throw new AssertionError("Closed a world with a live dependent");
        } catch (PlanningException failure) {
            require(failure.report().status() == Status.AUTHORITY_UNRESOLVED &&
                        world.residentBytes() == resident,
                    "refused closure preserves the regional world and its budget");
        }
    }
    private static void ownership() throws Exception {
        guideOwnership();
        try (var fixture = new Fixture(BYTES, true); var profile = fixture.selectedProfile();
             var route = localSourceGuide()) {
            RegionalWorld world = fixture.world;
            fixture.nested = () -> expect(IllegalStateException.class, world::residentBytes);
            var wrongThread = new AtomicReference<Throwable>();
            Thread.ofVirtual()
                .start(() -> {
                    try {
                        world.residentBytes();
                    } catch (Throwable failure) {
                        wrongThread.set(failure);
                    }
                })
                .join();
            require(wrongThread.get() instanceof WrongThreadException,
                    "the world counter is confined to the owner thread");
            try (var window = fixture.sourceWindow(route, profile, 0)) {
                requireRetainedWorld(world);
                var plan = BoundPlan.nativeValue(window.plan());
                ready(plan);
                admit(plan);
                JniExecutionContract.finish(plan, driver());
            }
            require(world.residentBytes() == 0, "retiring a plan releases the world budget");
            world.close();
            world.close();
            expect(IllegalStateException.class, world::residentBytes);
        }
        try (var fixture = new Fixture(); var profile = fixture.selectedProfile();
             var route = localSourceGuide()) {
            fixture.nested = () -> expect(IllegalStateException.class, fixture.world::close);
            try (var window = fixture.sourceWindow(route, profile, 0)) {
                expect(IllegalStateException.class, () -> fixture.borrowed.consume(1));
                fixture.retireInputs();
                var plan = BoundPlan.nativeValue(window.plan());
                ready(plan);
                admit(plan);
                JniExecutionContract.finish(plan, driver());
            }
        }
        try (var fixture = new Fixture(); var profile = fixture.selectedProfile();
             var route = localSourceGuide()) {
            var original = new IllegalArgumentException("regional provider first cause");
            fixture.error = original;
            var failed = refusedWindow(Status.CALLBACK_FAILURE,
                                       () -> fixture.sourceWindow(route, profile, 0));
            require(failed.getCause() == original, "original provider cause");
            fixture.error = null;
            try (var window = fixture.sourceWindow(route, profile, 0)) {
                ready(BoundPlan.nativeValue(window.plan()));
            }
            require(failed.getCause() == original, "later success preserves the earlier cause");
            var failure = new AtomicReference<Throwable>();
            Thread.ofVirtual()
                .start(() -> {
                    try (var window = fixture.sourceWindow(route, profile, 0)) {
                        throw new AssertionError("accepted a second thread");
                    } catch (Throwable value) {
                        failure.set(value);
                    }
                })
                .join();
            require(failure.get() instanceof WrongThreadException,
                    "actual virtual thread confinement");
        }
        var failure = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try (var fixture = new Fixture(); var profile = fixture.selectedProfile();
                     var route = localSourceGuide();
                     var window = fixture.sourceWindow(route, profile, 0)) {
                    var plan = BoundPlan.nativeValue(window.plan());
                    ready(plan);
                    admit(plan);
                    JniExecutionContract.finish(plan, driver());
                } catch (Throwable value) {
                    failure.set(value);
                }
            })
            .join();
        require(failure.get() == null, "virtual thread regional owner " + failure.get());
    }
    private static void acquisitionFaults() {
        try (var fixture = new Fixture(); var profile = fixture.selectedProfile();
             var route = sourceGuide(1)) {
            var input = physicalWindow(fixture, profile, new Revision(300, 1), 4096);
            var loads = new AtomicInteger();
            var overdraw = refusedWindow(Status.WORK_LIMIT,
                                         () -> route.refineSource(0, input, (region, context) -> {
                                             loads.incrementAndGet();
                                             fixture.borrowed = context;
                                             require(!context.consume(context.remainingWork() + 1),
                                                     "acquisition work denied");
                                             return null;
                                         }, fixture.world));
            require(overdraw.getCause() == null, "invalid return cannot replace the work refusal");
            expect(IllegalStateException.class, fixture.borrowed::remainingWork);

            var shortScratch = refusedWindow(
                Status.MEMORY_LIMIT, () -> route.refineSource(0, input, (region, context) -> {
                    loads.incrementAndGet();
                    expect(IllegalStateException.class, () -> context.allocate(4096, 8));
                    return null;
                }, fixture.world));
            require(shortScratch.getCause() == null,
                    "invalid return cannot replace the scratch refusal");

            var uncaughtScratch = refusedWindow(
                Status.MEMORY_LIMIT, () -> route.refineSource(0, input, (region, context) -> {
                    loads.incrementAndGet();
                    context.allocate(4096, 8);
                    throw new AssertionError("scratch request unexpectedly fit");
                }, fixture.world));
            require(uncaughtScratch.getCause() == null, "private scratch signal stays internal");

            var marker = new IllegalArgumentException("host error after scratch refusal");
            var host = refusedWindow(
                Status.CALLBACK_FAILURE, () -> route.refineSource(0, input, (region, context) -> {
                    loads.incrementAndGet();
                    expect(IllegalStateException.class, () -> context.allocate(4096, 8));
                    throw marker;
                }, fixture.world));
            require(host.getCause() == marker, "an actual host exception keeps its identity");
            require(loads.get() == 4 && fixture.world.residentBytes() == 0,
                    "each refusal exits before another acquisition or retained window");
            try (var result = fixture.sourceWindow(route, profile, 0)) {
                ready(BoundPlan.nativeValue(result.plan()));
            }
            require(fixture.loads == 2 && fixture.world.residentBytes() == 0,
                    "a subsequent explicit opening can acquire and release the two regions");
        }
    }
    private static void resources() {
        guideResources();
        acquisitionFaults();
        expect(IllegalArgumentException.class,
               () -> RegionalWorld.open(new JniSessionContract.World(), -1));
        long control = NativeRegionalWorld.controlBytes();
        var refused =
            NativeRegionalWorld.create(new JniSessionContract.World(), control - 1, BYTES);
        require(refused.world().isEmpty() && refused.status() == Status.MEMORY_LIMIT,
                "world control one short");
        try (var world = NativeRegionalWorld.create(new JniSessionContract.World(), control, BYTES)
                             .world()
                             .orElseThrow()) {
            require(world.residentBytes() == 0, "exact world control no implicit detail");
        }
        try (var fixture = new Fixture(); var profile = fixture.selectedProfile();
             var route = localSourceGuide()) {
            var window = new Revision(300, 1);
            var noWork = new RegionalRefinement.Profiled(
                fixture.host.revision, window, RegionalRouteContract.REST, profile,
                new RegionalRefinement.WindowLimits(0, LOOKUP_BYTES, BYTES, BYTES));
            refusedWindow(Status.WORK_LIMIT,
                          () -> route.refineSource(0, noWork, fixture::loadSource, fixture.world));
            require(fixture.loads == 0, "physical load cannot start with an empty work grant");
            var noLoad = new RegionalRefinement.Profiled(
                fixture.host.revision, window, RegionalRouteContract.REST, profile,
                new RegionalRefinement.WindowLimits(WORK, LOOKUP_BYTES, BYTES, 0));
            refusedWindow(Status.MEMORY_LIMIT,
                          () -> route.refineSource(0, noLoad, fixture::loadSource, fixture.world));
            require(fixture.world.residentBytes() == 0, "refused load leaves no shared payload");
            try (var result = fixture.sourceWindow(route, profile, 0)) {
                ready(BoundPlan.nativeValue(result.plan()));
            }
            require(fixture.world.residentBytes() == 0,
                    "a later load can use the same aggregate cap");
        }
        try (var fixture = new Fixture(0, true); var profile = fixture.selectedProfile();
             var route = localSourceGuide()) {
            refusedWindow(Status.MEMORY_LIMIT, () -> fixture.sourceWindow(route, profile, 0));
            require(fixture.world.residentBytes() == 0,
                    "failed aggregate capture leaves no payload");
        }
    }
    private static void settle(NativePlan plan, ExecutionDriver driver,
                               NativeExecution.Command command) {
        JniExecutionContract.snapshot(
            plan.acknowledge(JniExecutionContract.apply(plan, driver, command)));
    }
    static void disturbRegionalFrontier(ExecutionDriver driver) {
        // A measurable host deviation inside the profile's 1e-6 boundary tolerance.
        var before = driver.current;
        var state = before.state();
        driver.current =
            new Observation(before.body(), before.source(), before.version() + 1, before.time(),
                            new State(state.position().add(new Vec3(1e-8, 0, 0)), state.velocity(),
                                      state.support(), state.hostState()),
                            before.owner());
    }
    private static void consumers() {
        liveRouteConsumers();
        declaredProvider();
        geometryProvider();
        sourceProvider();
        profiledSourceProvider();
        sourceDomains();
        profiledSourceRepair();
        regionalStopRestart();
        sourceStopRestart(false);
        sourceStopRestart(true);
        JniRegionalRepairContract.run();
        long referencePeak = -1;
        for (int count : List.of(4, 12))
            try (var fixture = new Fixture(); var profile = fixture.selectedProfile();
                 var route = sourceGuide(count);
                 var first = fixture.sourceWindow(route, profile, 0)) {
                var plan = BoundPlan.nativeValue(first.plan());
                require(!first.finalStep(), "rolling route starts with a nonfinal window");
                ready(plan);
                admit(plan);
                var driver = driver();
                long maximum = 0, previousWork = 0;
                for (int index = 1; index < count; index++) {
                    var permit = new Revision(800 + index, 1);
                    State expectedFrontier;
                    try (var next = fixture.sourceWindow(route, profile, index)) {
                        require(next.finalStep() == (index == count - 1),
                                "only the last source window reaches the guide destination");
                        var successor = BoundPlan.nativeValue(next.plan());
                        ready(successor);
                        expectedFrontier = successor.sequence().orElseThrow().initial();
                        long aggregate =
                            plan.regionalResidentBytes() + successor.regionalResidentBytes();
                        require(plan.stageRegional(successor, permit, aggregate - 1) ==
                                    MovementStatus.MEMORY_LIMIT,
                                "one byte short staged aggregate");
                        require(successor.sequence().isPresent(),
                                "refused transfer preserves proposal");
                        var staged = plan.stageRegional(successor, permit, aggregate);
                        require(staged == MovementStatus.READY,
                                "real successor transfer " + index + " " + staged);
                        maximum = Math.max(maximum, fixture.world.residentBytes());
                    }
                    // The consumed successor is already closed. Its sequence allocator
                    // must stay live until native retirement, not until this Java scope.
                    for (int step = 0; plan.regionalFrontier().isEmpty() && step < 32; step++) {
                        var command =
                            JniExecutionContract.command(plan.propose(driver.current, .25));
                        require(command.kind() != CommandKind.INTERRUPT,
                                "regional motion remains viable");
                        if (index == 1 && step == 1) {
                            var applied = JniExecutionContract.apply(plan, driver, command);
                            var unknown = new NativeExecution.Receipt(
                                command.execution(), command.sequence(), Disposition.UNKNOWN,
                                Issue.NONE, MovementStatus.READY, MovementRefusal.NONE,
                                Optional.empty(), Optional.empty(), Optional.empty(),
                                Optional.empty(), Optional.empty());
                            require(JniExecutionContract.snapshot(plan.acknowledge(unknown))
                                            .authority() == Authority.UNKNOWN,
                                    "unknown receipt preserves staged resources and authority");
                            expect(IllegalStateException.class, plan::close);
                            require(plan.propose(driver.current, .25).command().isEmpty() &&
                                        plan.pending().command().orElseThrow().equals(command),
                                    "no implicit replay of applied regional effect");
                            JniExecutionContract.snapshot(plan.acknowledge(applied));
                        } else
                            settle(plan, driver, command);
                    }
                    var frontier = plan.regionalFrontier().orElseThrow();
                    require(frontier.permit().equals(permit) && driver.current.owner().isPresent(),
                            "settled retained frontier");
                    NativeExecution.Result proposed;
                    Revision selectedPermit = permit;
                    if (index == 1)
                        disturbRegionalFrontier(driver);
                    if (!driver.current.state().equals(expectedFrontier)) {
                        selectedPermit = new Revision(permit.identity(), permit.revision() + 1);
                        proposed = plan.proposeRegionalContinuation(driver.current, selectedPermit);
                    } else
                        proposed = plan.propose(driver.current, .25);
                    require(proposed.command().isPresent(), "regional continuation " + proposed);
                    var transition = JniExecutionContract.command(proposed);
                    require(
                        transition.kind() == CommandKind.TRANSITION &&
                            transition.regionalContinuation().orElseThrow().equals(
                                selectedPermit) &&
                            transition.candidate().phase().initial().equals(driver.current.state()),
                        "actual protected transition from observed frontier");
                    settle(plan, driver, transition);
                    long work = JniExecutionContract.snapshot(plan.execution()).work();
                    require(work >= previousWork, "authority grant never reset by successor");
                    previousWork = work;
                }
                JniExecutionContract.finish(plan, driver);
                require(Math.abs(driver.current.state().position().x() - 2 * count) < 1e-9 &&
                            plan.regionalResidentBytes() == 0,
                        "long rolling arrival and detail release");
                plan.close();
                require(fixture.world.residentBytes() == 0,
                        "all consumed plan/sequence allocators retire");
                if (referencePeak < 0)
                    referencePeak = maximum;
                require(maximum == referencePeak,
                        "shared payload peak stays constant across route lengths");
                System.out.println("regional windows " + count + " peak shared bytes " + maximum);
            }
    }
    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NativeLibrary.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException(category);
        }
        System.out.println("JNI regional plan " + category + " passed");
    }
}

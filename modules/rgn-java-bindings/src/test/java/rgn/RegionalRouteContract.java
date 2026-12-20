// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.coordination.PermitProtection;
import rgn.coordination.PhaseCoordination;
import rgn.geometry.Bounds;
import rgn.geometry.Triangle;
import rgn.geometry.Vec3;
import rgn.geometry.PlacementRotation;
import rgn.geometry.Rotation;
import rgn.internal.jni.navigation.plan.BoundPlan;
import rgn.internal.jni.navigation.regional.NativeRegionalRouteQuery;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.MovementValidator;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.configuration.NavigationRequest.Search;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.NavigationRecovery;
import rgn.navigation.configuration.NavigationSections.Execution;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundRequest.Mesh;
import rgn.navigation.ground.GroundRequest.Up;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.regional.RegionalGeometry;
import rgn.navigation.regional.RegionalRefinement;
import rgn.navigation.regional.RegionalRoute.Anchor;
import rgn.navigation.regional.RegionalRoute.AnchorLookup;
import rgn.navigation.regional.RegionalRoute.Edge;
import rgn.navigation.regional.RegionalRoute.Evaluation;
import rgn.navigation.regional.RegionalRoute.Expansion;
import rgn.navigation.regional.RegionalRoute.Input;
import rgn.navigation.regional.RegionalRoute.RegisteredInput;
import rgn.navigation.regional.RegionalRoute.Limits;
import rgn.navigation.regional.RegionalRoute.Port;
import rgn.navigation.regional.RegionalRoute.PortLookup;
import rgn.navigation.regional.RegionalRoute;
import rgn.navigation.regional.RegionalWorld;
import rgn.navigation.search.SearchStrategy;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.volume.VolumeHost;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;

public final class RegionalRouteContract {
    static final String PHYSICAL_SEARCH = "host.regional";
    static final int REGIONS = 12;
    static final long FIRST_ACTION = 90;
    private static final Revision TOPOLOGY = new Revision(3, 1);
    private static final Revision WINDOW = new Revision(50, 1);
    static final Revision WORLD = new Revision(49, 1);
    static final Revision REFINEMENT_PROFILE = new Revision(200, 2);
    static final Vec3 REST = new Vec3(0, 0, 0);

    enum DetailKind { DECLARED, GROUND, VOLUME }
    private enum RenewalCase { SMALL, LARGE, STALE, REVOKED }
    private enum TransferCase { APPLIED, RENEWED_UNKNOWN, MISSING, STALE, REVOKED }

    static final class Host implements RegionalRoute.Host {
        private final boolean blocked;
        private final boolean missingPort;
        private final long arrival;
        private final long goal;
        private int anchorCalls;
        private int portCalls;
        private int evaluations;
        private RuntimeException portFailure;

        private Host(boolean blocked, boolean missingPort) { this(blocked, missingPort, false); }

        private Host(boolean blocked, boolean missingPort, boolean physical) {
            this(blocked, missingPort, physical ? 1 : 2);
        }

        Host(boolean blocked, boolean missingPort, long arrival) {
            this(blocked, missingPort, arrival, REGIONS - 1);
        }

        Host(boolean blocked, boolean missingPort, long arrival, long goal) {
            this.blocked = blocked;
            this.missingPort = missingPort;
            this.arrival = arrival;
            this.goal = goal;
        }

        @Override
        public Evaluation evaluate(long state, long availableWork) {
            evaluations++;
            return new Evaluation(Status.READY, Math.max(0, goal - state), 1);
        }

        @Override
        public Expansion expand(long state, long capacity, long availableWork) {
            long action = FIRST_ACTION + 2 * state;
            var edges = blocked ? List.<Edge>of()
                                : List.of(new Edge(state + 1, action, 3, 1),
                                          new Edge(state + 1, action + 1, 1, 0));
            return new Expansion(Status.READY, edges, 1);
        }

        @Override
        public AnchorLookup anchor(long state, long availableWork) {
            anchorCalls++;
            return new AnchorLookup(Status.READY, new Anchor(new Revision(100 + state, 1), 0), 1);
        }

        @Override
        public PortLookup port(long from, long target, long action, long availableWork) {
            portCalls++;
            if (portFailure != null)
                throw portFailure;
            require(target == from + 1 && action == FIRST_ACTION + 2 * from + 1, "selected action");
            if (missingPort) {
                return new PortLookup(Status.MISSING_DATA, Optional.empty(), 1);
            }
            var movement = new CubicMovement(new Revision(action, 1), 2, 4, 4, 2, 0, 2, 0, 0, 0,
                                             MovementMetric.SPATIAL, Contact.ENDPOINT_SUPPORT,
                                             EndpointSupport.ANY);
            return new PortLookup(Status.READY, Optional.of(new Port(1, arrival, movement)), 1);
        }
    }

    private static void require(boolean condition, String detail) {
        if (!condition) {
            throw new AssertionError(detail);
        }
    }

    static Input input(SearchStrategy strategy, boolean complete, long edgeCapacity) {
        return new Input(TOPOLOGY, 0, REGIONS - 1, 4, strategy, complete,
                         new Limits(4096, 32, 32, 1 << 18, edgeCapacity, 128, 4096));
    }

    static RegionalRoute.Report finish(RegionalRoute route) {
        for (int step = 0; step < 32 && route.report().status() == Status.PLANNING; step++) {
            route.advance(1);
        }
        return route.report();
    }

    private static void journey(Path library, SearchStrategy strategy) throws Exception {
        var host = new Host(false, false);
        try (var route = RegionalRoute.open(library, input(strategy, true, 2), host)) {
            var pending = route.report();
            var absent = route.copyPathPage(0, 3, 128);
            require(absent.status() == Status.ABSENT && absent.path().isEmpty() &&
                        absent.route().equals(pending),
                    "a pending guide cannot publish pages or spend copy work");
            var report = finish(route);
            require(report.status() == Status.READY && report.cost() == REGIONS - 1 &&
                        report.pathSteps() == REGIONS,
                    "search the regional guide");
            var noMemory = route.copyPathPage(0, 3, 0);
            var end = route.copyPathPage(REGIONS, 3, 0);
            var beyond = route.copyPathPage(REGIONS + 1, 3, 128);
            require(noMemory.status() == Status.MEMORY_LIMIT && noMemory.path().isEmpty() &&
                        end.status() == Status.READY && end.path().isEmpty() &&
                        beyond.status() == Status.INVALID && beyond.path().isEmpty() &&
                        route.report().equals(report),
                    "empty or refused pages leave the path unmaterialized and preserve work");
            var first = route.copyPathPage(0, 3, 128);
            require(first.status() == Status.READY && first.route().pathSteps() == REGIONS &&
                        first.path().size() == 3 && first.path().getFirst().action().isEmpty() &&
                        first.path().get(1).action().orElseThrow() == FIRST_ACTION + 1 &&
                        first.route().work() - report.work() == REGIONS + 3,
                    "materialize the path once and charge the first three published rows");
            var last = route.copyPathPage(REGIONS - 1, 3, 128);
            require(last.status() == Status.READY && last.path().size() == 1 &&
                        last.path().getFirst().state() == REGIONS - 1 &&
                        last.route().work() - first.route().work() == 1,
                    "copy only the remaining row from the cached path");
            var copy = route.copyPath();
            require(copy.status() == Status.READY && copy.path().size() == REGIONS &&
                        copy.path().subList(0, 3).equals(first.path()) &&
                        copy.path().getLast().equals(last.path().getFirst()) &&
                        copy.route().work() - last.route().work() == REGIONS,
                    "the complete copy uses the same cached values");
            require(host.anchorCalls == 0 && host.portCalls == 0, "no detail queries in search");
            var result = route.resolve(4, WINDOW, 0);
            var step = result.step().orElseThrow();
            require(
                result.status() == Status.READY &&
                    step.initial().region().equals(new Revision(104, 1)) &&
                    step.terminal().region().equals(new Revision(105, 1)) &&
                    step.window().equals(WINDOW) &&
                    step.port().orElseThrow().model().equals(new Revision(FIRST_ACTION + 9, 1)) &&
                    host.anchorCalls == 2 && host.portCalls == 1,
                "lookup only the chosen step");
            require(route.publishRevision(new Revision(3, 2)) == Status.READY &&
                        route.resolve(4, WINDOW, 0).status() == Status.STALE &&
                        route.copyPathPage(0, 1, 128).status() == Status.STALE &&
                        host.anchorCalls == 2,
                    "revision publication retires both lookup and page access");
        }
    }

    private static void refusal(Path library, Input input, Host host, Status expected)
        throws Exception {
        try (var route = RegionalRoute.open(library, input, host)) {
            require(finish(route).status() == expected, "explicit topology refusal " + expected);
        } catch (NavigationPlan.PlanningException failure) {
            require(failure.report().status() == expected, "explicit refusal at open " + expected);
        }
        require(host.anchorCalls == 0 && host.portCalls == 0, "no lookup on a refused guide");
    }

    static State stateAt(double x) {
        return new State(new Vec3(x, 0, 0), REST, OptionalLong.empty(), 0);
    }

    static RegionalRefinement.Load region(Revision revision) {
        double x = revision.identity();
        var bounds = new Bounds(new Vec3(x - .5, -1, -1), new Vec3(x + .5, 1, 1));
        var move = new CubicMovement(revision, 2, 4, 4, 2, 0, 2, 0, 0, 0, MovementMetric.SPATIAL,
                                     Contact.ENDPOINT_SUPPORT, EndpointSupport.ANY);
        var nodes = List.of(new RegionalRefinement.Node(stateAt(x), 0, 1),
                            new RegionalRefinement.Node(stateAt(x + .25), 1, 1));
        var edges =
            List.of(new RegionalRefinement.Edge(1, move), new RegionalRefinement.Edge(0, move));
        return new RegionalRefinement.Load(
            Status.READY, new RegionalRefinement.Region(revision, bounds, nodes, edges, true), 1);
    }

    private static RegionalRefinement physicalInput(long transferBytes) {
        return physicalInput(WINDOW, transferBytes, 4096);
    }

    private static RegionalRefinement physicalInput(Revision window, long transferBytes,
                                                    long loadBytes) {
        return new RegionalRefinement(
            WORLD, window, REST,
            new RegionalRefinement.Settings(SearchStrategy.A_STAR, .001, .001, .001, .25),
            new RegionalRefinement.Limits(100000, 0, transferBytes, loadBytes, 32, 32, 65536, 4096,
                                          4096, 8, 65536, 65536, 4096));
    }

    static RegionalRefinement geometryInput(Revision window, long loadBytes) {
        return new RegionalRefinement(
            WORLD, window, REST,
            new RegionalRefinement.Settings(SearchStrategy.A_STAR, .001, .001, .001, .25),
            new RegionalRefinement.Limits(1000000, 0, 4096, loadBytes, 2048, 2048, 1 << 21, 4096,
                                          4096, 8, 65536, 65536, 4096));
    }

    private static void physicalSettings(Path library) throws Exception {
        var physical = physicalInput(4096);
        var stale = new RegionalRefinement(new Revision(WORLD.identity(), WORLD.revision() + 1),
                                           physical.window(), physical.gravity(),
                                           physical.settings(), physical.limits());
        var differentGravity = new RegionalRefinement(physical.world(), physical.window(),
            new Vec3(0, -1, 0), physical.settings(), physical.limits());
        var invalidStep = new RegionalRefinement(physical.world(), physical.window(), physical.gravity(),
            new RegionalRefinement.Settings(SearchStrategy.DIJKSTRA, .001, .001, .001, 0),
            physical.limits());
        try (var route = RegionalRoute.open(library, input(SearchStrategy.A_STAR, true, 2),
                                           new Host(false, false));
             var world = RegionalWorld.open(WORLD, REST, (body, phase, bounds, work) -> {
                 throw new AssertionError("A rejected configuration must not validate movement");
             })) {
            var guide = finish(route);
            require(guide.status() == Status.READY, "found guide before physical preflight");
            for (var rejected : List.of(stale, differentGravity, invalidStep)) {
                try (var ignored = route.refineInWorld(0, rejected, (revision, bytes, work) -> {
                    throw new AssertionError("A rejected configuration must not load detail");
                }, world)) {
                    throw new AssertionError("Accepted inconsistent regional physical settings");
                } catch (NavigationPlan.PlanningException refusal) {
                    require(refusal.report().status() == (rejected == stale ? Status.STALE : Status.INVALID)
                                && route.report().equals(guide),
                            "typed refusal preserves the guide and its grant: " + refusal.report());
                }
            }
        }
    }

    static NavigationProfile refinementProfile(long states, Domain... domains) {
        return refinementProfile(states, null, domains);
    }

    static NavigationProfile refinementProfile(long states, String key, Domain... domains) {
        return refinementProfile(states, key, null, domains);
    }

    static NavigationProfile refinementProfile(long states, String key, NavigationRecovery recovery,
                                               Domain... domains) {
        try (var builder = NavigationProfile.profile(
                 NavigationContextContract.chainSettings(100000, 65536, 0, 65536))) {
            builder.routing(SearchStrategy.DIJKSTRA)
                .execution(new PreparationSettings(.001, .001, .001, .25))
                .limits(new NavigationProfile.Limits(states, 2048, 1 << 21, 4096, 4096, 8,
                    65536, 65536, 4096));
            if (recovery != null)
                builder.execution(new Execution(.001, .001, .001, .25, 4096)).recovery(recovery).end();
            if (domains.length != 0)
                builder.commonRoutingDomains(domains);
            if (key != null)
                builder.routing().search(key, new Search(states, 2048, 1 << 21));
            return builder.resolveForSource();
        }
    }

    static SearchRegistry physicalRegistry(DelegatingSearchFixture factory) {
        return searchRegistry(PHYSICAL_SEARCH, factory);
    }

    static SearchRegistry searchRegistry(String key, DelegatingSearchFixture factory) {
        return searchRegistry(key, factory, 1);
    }

    static SearchRegistry searchRegistry(String key, DelegatingSearchFixture factory, int liveQueries) {
        var result = SearchRegistry.create(new SearchRegistry.Limits(1, 256, 4096, 8192, 65536, liveQueries),
                                           new SearchRegistry.DelegationLimits(1, 1, 128));
        var registry = result.registry().orElseThrow();
        if (registry.add(key, factory).status() == Status.READY)
            return registry;
        registry.close();
        throw new AssertionError("Failed to register " + key);
    }

    static RegisteredInput registered(Input input, String key, long maximumKeyBytes, long work) {
        var limits = input.limits();
        return new RegisteredInput(
            input.topology(), input.start(), input.goal(), input.body(), key, maximumKeyBytes,
            input.complete(),
            new Limits(work, limits.maximumStates(), limits.maximumQueuedEntries(),
                       limits.maximumSearchBytes(), limits.maximumEdgesPerExpansion(),
                       limits.maximumEdgeBytes(), limits.maximumPathBytes()));
    }

    private static void guideRegistry() {
        String key = "host.regional";
        long bytes = key.length();
        var input = input(SearchStrategy.DIJKSTRA, true, 2);
        long work = input.limits().work();
        var host = new Host(false, false, 0L);
        var factory = new DelegatingSearchFixture();
        factory.key = "rgn.dijkstra";
        try (var registry = searchRegistry(key, factory)) {
            refuseGuide(registered(input, "absent", bytes, work), host, registry,
                        Status.UNSUPPORTED, 12);
            refuseGuide(registered(input, key, bytes - 1, work), host, registry,
                        Status.MEMORY_LIMIT, 0);
            refuseGuide(registered(input, key, bytes, 2 * bytes - 1), host, registry,
                        Status.WORK_LIMIT, bytes);
            require(host.evaluations == 0 && factory.created == 0,
                    "refused guide keys never enter graph or strategy callbacks");
            try (var route =
                     RegionalRoute.open(registered(input, key, bytes, work), host, registry)) {
                require(factory.created == 1 && route.report().work() >= 2 * bytes &&
                            finish(route).status() == Status.READY,
                        "the selected strategy searches under the original grant");
                var page = route.copyPathPage(0, 2, input.limits().maximumPathBytes());
                require(page.status() == Status.READY && page.path().size() == 2 &&
                            page.path().get(1).action().orElseThrow() == FIRST_ACTION + 1 &&
                            factory.advanced > 0 && factory.copied == 1,
                        "the registered search produces the real guide page");
                try {
                    registry.close();
                    throw new AssertionError("Released a registry held by the guide");
                } catch (SearchException refused) {
                    require(refused.status() == Status.AUTHORITY_UNRESOLVED,
                            "guide search pins its registry");
                }
            }
            require(factory.closed == 1 && registry.inspect().liveJavaQueries() == 0,
                    "closing the guide retires the selected query");
        }
    }

    private static void refuseGuide(RegisteredInput input, Host host, SearchRegistry registry,
                                    Status expected, long spent) {
        try (var unexpected = RegionalRoute.open(input, host, registry)) {
            throw new AssertionError("Opened a guide after " + expected);
        } catch (NavigationPlan.PlanningException refusal) {
            require(refusal.report().status() == expected && refusal.report().work() == spent,
                    "refused guide key preserves its exact debit");
        }
    }

    private static void regionalSearch(Path library) throws Exception {
        var factory = new DelegatingSearchFixture();
        factory.key = "rgn.dijkstra";
        try (var registry = physicalRegistry(factory);
             var route = RegionalRoute.open(library, input(SearchStrategy.A_STAR, true, 2),
                                            new Host(false, false, 0L));
             var world = RegionalWorld.open(
                 WORLD, REST,
                 (body, phase, bounds, work) -> new MovementValidator.Validation(Status.READY, 1));
             var profile = refinementProfile(2048, PHYSICAL_SEARCH, Domain.VOLUME)) {
            var guide = finish(route);
            require(guide.status() == Status.READY && factory.created == 0,
                    "the global guide uses its own builtin strategy");
            var input = new RegionalRefinement.Profiled(
                WORLD, WINDOW, REST, profile, geometryInput(WINDOW, 1 << 21).windowLimits());
            try (var unexpected = route.refineGeometry(0, input, (revision, bytes, work) -> {
                throw new AssertionError("An unknown physical strategy must not load a region");
            }, world)) {
                throw new AssertionError("Accepted a key absent from the builtin registry");
            } catch (NavigationPlan.PlanningException refusal) {
                require(refusal.report().status() == Status.UNSUPPORTED &&
                            refusal.report().work() == 0 && route.report().equals(guide),
                        "unavailable strategy refuses before resolving the guide");
            }
            try (var window = route.refineGeometry(
                     0, input.withSearchRegistry(registry),
                     (revision, bytes, work) -> nativeRegion(revision, DetailKind.VOLUME), world)) {
                require(prepare(window.plan()).status() == Status.READY && factory.created == 1 &&
                            factory.copied > 0,
                        "the physical query uses the selected delegate and copies its path");
            }
            require(factory.closed == 1 && registry.inspect().liveJavaQueries() == 0,
                    "closing the window retires the delegate");
        }
    }

    private static void profiledRefinement(Path library) throws Exception {
        try (var route = RegionalRoute.open(library, input(SearchStrategy.A_STAR, true, 2),
                 new Host(false, false, true));
             var world = RegionalWorld.open(WORLD, REST,
                 (body, phase, bounds, work) -> new MovementValidator.Validation(Status.READY, 1));
             var profile = refinementProfile(64);
             var restricted = refinementProfile(64, Domain.GROUND);
             var small = refinementProfile(1)) {
            var guide = finish(route);
            var base = physicalInput(4096);
            var refused = new RegionalRefinement.Profiled(WORLD, WINDOW, REST, restricted, base.windowLimits());
            try (var ignored = route.refineInWorld(0, refused, (revision, bytes, work) -> {
                throw new AssertionError("An unsupported profile must not load geometry");
            }, world)) {
                throw new AssertionError("Accepted a profile with a regional domain restriction");
            } catch (NavigationPlan.PlanningException failure) {
                require(failure.report().status() == Status.UNSUPPORTED
                            && route.report().equals(guide), "no regional lookups on incompatible profile");
            }
            var tiny = new RegionalRefinement.Profiled(WORLD, WINDOW, REST, small, base.windowLimits());
            try (var result = route.refineInWorld(0, tiny, (revision, bytes, work) -> region(revision),
                                                 world)) {
                require(prepare(result.plan()).status() == Status.MEMORY_LIMIT,
                        "the profile limits native search");
            } catch (NavigationPlan.PlanningException failure) {
                require(failure.report().status() == Status.MEMORY_LIMIT, "profile search memory");
            }
            var selected = new RegionalRefinement.Profiled(WORLD, WINDOW, REST, profile, base.windowLimits());
            try (var result = route.refineInWorld(0, selected, (revision, bytes, work) -> region(revision),
                                                 world)) {
                profile.close();
                require(prepare(result.plan()).status() == Status.READY && result.lookupWork() > 0,
                        "the captured profile survives its Java owner");
            }
        }
    }

    private static void undeclaredCatalogueIdentity(Path library) throws Exception {
        try (var route = RegionalRoute.open(library, input(SearchStrategy.A_STAR, true, 2),
                                            new Host(false, false, 0L));
             var world = RegionalWorld.open(
                 WORLD, REST,
                 (body, phase, bounds, work) -> new MovementValidator.Validation(Status.READY, 1));
             var profileBuilder = NavigationProfile.profile(
                 NavigationContextContract.chainSettings(100000, 65536, 0, 65536))) {
            var movement = region(new Revision(100, 1)).region().edges().getFirst().movement();
            var named =
                new NavigationProfile.NamedMove("regional", movement, OptionalDouble.empty());
            profileBuilder.routing(SearchStrategy.DIJKSTRA)
                .execution(new PreparationSettings(.001, .001, .001, .25))
                .limits(new NavigationProfile.Limits(64, 2048, 1 << 21, 4096, 4096, 8, 65536, 65536,
                                                     4096));
            try (var profile = profileBuilder.movements(List.of(named), List.of(named.key()))
                                   .resolve(new Revision(201, 1))) {
                var guide = finish(route);
                var input = new RegionalRefinement.Profiled(
                    WORLD, WINDOW, REST, profile, geometryInput(WINDOW, 1 << 21).windowLimits());
                try (var unexpected = route.refineGeometry(0, input, (revision, bytes, work) -> {
                    throw new AssertionError(
                        "A provider without selected model keys must not be called");
                }, world)) {
                    throw new AssertionError("Accepted catalogue without provider identity");
                } catch (NavigationPlan.PlanningException refusal) {
                    require(refusal.report().status() == Status.UNSUPPORTED &&
                                refusal.report().work() == 0 && route.report().equals(guide),
                            "Java keeps the refusal before accessing undeclared identities");
                }
            }
        }
    }

    private static void regionalDomains(Path library) throws Exception {
        for (var domain : Domain.values()) {
            var allowed = domain == Domain.GROUND ? DetailKind.GROUND : DetailKind.VOLUME;
            var denied = domain == Domain.GROUND ? DetailKind.VOLUME : DetailKind.GROUND;
            try (var route = RegionalRoute.open(library, input(SearchStrategy.A_STAR, true, 2),
                     new Host(false, false, 0L));
                 var world = RegionalWorld.open(WORLD, REST, (body, phase, bounds, work) ->
                         new MovementValidator.Validation(Status.READY, 1));
                 var profile = refinementProfile(2048, domain)) {
                require(finish(route).status() == Status.READY, "regional guide for domain filtering");
                var base = geometryInput(WINDOW, 1 << 21);
                var filtered = new RegionalRefinement.Profiled(WORLD, WINDOW, REST, profile,
                                                                base.windowLimits());
                var loaded = new ArrayList<Long>();
                try (var wrong = route.refineGeometry(0, filtered, (revision, bytes, work) -> {
                    loaded.add(revision.identity());
                    return nativeRegion(revision, revision.identity() == 100L ? allowed : denied);
                }, world)) {
                    throw new AssertionError("accepted a window with an excluded destination region");
                } catch (NavigationPlan.PlanningException refusal) {
                    require(refusal.report().status() == Status.UNSUPPORTED
                                && loaded.equals(List.of(100L, 101L)),
                        "both typed regions must satisfy the profile");
                }
                try (var matching = route.refineGeometry(0, filtered,
                         (revision, bytes, work) -> nativeRegion(revision, allowed), world)) {
                    require(prepare(matching.plan()).status() == Status.READY,
                            "a window in the selected domain still refines");
                }
            }
        }
    }

    static State tileState(double x, DetailKind kind) {
        return new State(new Vec3(x, .5, .5), REST,
                         kind == DetailKind.GROUND ? OptionalLong.of(7) : OptionalLong.empty(), 0);
    }

    static RegionalGeometry.Load nativeRegion(Revision revision, DetailKind kind) {
        double x = 2 * (revision.identity() - 100);
        boolean ground = kind == DetailKind.GROUND;
        var move = new CubicMovement(new Revision(ground ? 80 : 81, 1), 2, 4, 4, 2, 2, 2, 1, 0, 0,
                                     MovementMetric.SPATIAL,
                                     ground ? Contact.CONTINUOUS_SUPPORT : Contact.ENDPOINT_SUPPORT,
                                     ground ? EndpointSupport.REQUIRED : EndpointSupport.ANY);
        var entry = tileState(.5, kind);
        var exit = tileState(1.5, kind);
        RegionalGeometry.Source source;
        if (ground) {
            var a = REST;
            var b = new Vec3(0, 0, 2);
            var c = new Vec3(2, 0, 0);
            var d = new Vec3(2, 0, 2);
            var mesh =
                new Mesh(List.of(new Triangle(a, b, c), new Triangle(c, b, d)), REST, Up.POSITIVE_Y,
                         new Bounds(new Vec3(-.5, -1, -.5), new Vec3(2.5, 2, 2.5)), .25, .125, 1,
                         .125, .25, .00001, 45, 1.3f, 12, 0, 0, 6);
            source = new RegionalGeometry.Ground(
                mesh, List.of(entry, exit), List.of(move), 1, 1,
                new RegionalGeometry.GroundLimits(1 << 20, 1 << 20, 4096, 1024, 1 << 20, 1),
                (polygon, point, available)
                    -> new GroundHost.Sample(
                        Status.READY,
                        new State(new Vec3(point.x(), .5, point.z()), REST, OptionalLong.of(7), 0),
                        1));
        } else {
            var domain = new VolumeRequest.Domain(REST, new Bounds(REST, new Vec3(2, 2, 2)), 2);
            source = new RegionalGeometry.Volume(
                domain, entry, exit, List.of(new VolumeRequest.Variant(REST, 0)),
                List.of(new VolumeRequest.Move(move, 8)),
                new RegionalGeometry.VolumeLimits(1 << 20, 1 << 20, 4096, 1 << 20, 1 << 16, 128),
                (bounds, available)
                    -> new VolumeHost.Classification(Status.READY, VolumeHost.Region.FREE, 1));
        }
        var region = new RegionalGeometry.Region(
            revision, new Bounds(new Vec3(x, 0, 0), new Vec3(x + 2, 2, 2)), new Vec3(x, 0, 0),
            revision.identity() % 2 == 0
                ? Optional.empty()
                : Optional.of(new PlacementRotation(new Rotation.Cardinal(Rotation.Axis.POSITIVE_X,
                                                                          Rotation.Axis.POSITIVE_Y,
                                                                          Rotation.Axis.POSITIVE_Z),
                                                    0, 0)),
            source);
        return new RegionalGeometry.Load(Status.READY, region, 1);
    }

    static NavigationPlan.Report prepare(NavigationPlan plan) {
        for (int i = 0; i < 32 && plan.report().status() == Status.PLANNING; ++i) {
            plan.advance(1);
        }
        return plan.report();
    }

    private static RegionalRefinement.Result refine(Path library) throws Exception {
        var loaded = new ArrayList<Long>();
        RegionalRefinement.Provider provider = (revision, bytes, work) -> {
            loaded.add(revision.identity());
            return region(revision);
        };
        MovementValidator world = (body, phase, bounds, work) -> {
            require(body == 4, "the plan validates the same body as the guide");
            return new MovementValidator.Validation(Status.READY, 1);
        };
        try (var route = RegionalRoute.open(library, input(SearchStrategy.DIJKSTRA, true, 2),
                                            new Host(false, false, true))) {
            var beforeSearch = route.report();
            try (var ignored = route.refine(4, physicalInput(4096), provider, world)) {
                throw new AssertionError("planned a window before finding the route");
            } catch (NavigationPlan.PlanningException failure) {
                require(failure.report().status() == Status.ABSENT && loaded.isEmpty() &&
                            route.report().equals(beforeSearch),
                        "pending guide spends no lookup work and leaves its provider untouched");
            }
            require(finish(route).status() == Status.READY && loaded.isEmpty(),
                    "no physical loads during search");
            var beforeFirst = route.report();
            var nextRevision = new Revision(beforeFirst.topology().identity(),
                                            beforeFirst.topology().revision() + 1);
            try (var ignored = route.refine(4, physicalInput(0), (revision, bytes, work) -> {
                try {
                    route.publishRevision(nextRevision);
                    throw new AssertionError("published a revision during the guide borrow");
                } catch (IllegalStateException expected) {
                    // The native owner is borrowed until the physical provider returns.
                }
                try {
                    route.close();
                    throw new AssertionError("closed the guide during the borrow");
                } catch (IllegalStateException expected) {
                    // The route remains usable after the callback.
                }
                return provider.load(revision, bytes, work);
            }, world)) {
                throw new AssertionError("accepted an empty transfer grant");
            } catch (NavigationPlan.PlanningException failure) {
                require(failure.report().status() == Status.MEMORY_LIMIT &&
                            failure.missingRegion().isEmpty() &&
                            loaded.equals(List.of(104L)) &&
                            route.report().topology().equals(beforeFirst.topology()),
                        "transfer quota stops before loading a second region");
            }
            long firstLookup = route.report().work() - beforeFirst.work();
            loaded.clear();
            var physical = physicalInput(4096);
            long beforeLast = route.report().work();
            try (var last = route.refine(10, physical, provider, world)) {
                require(
                    last.finalStep() && loaded.equals(List.of(110L, 111L)) &&
                        last.lookupWork() == route.report().work() - beforeLast &&
                        last.lookupWork() == 10 &&
                        firstLookup == beforeFirst.pathSteps() + last.lookupWork(),
                    "materialize the path once and charge only selected-step lookup thereafter");
            }
            loaded.clear();
            var absent = new Revision(105, 1);
            try (var ignored = route.refine(4, physical, (revision, bytes, work) -> {
                loaded.add(revision.identity());
                return revision.equals(absent)
                    ? new RegionalRefinement.Load(Status.MISSING_DATA, null, 1)
                    : region(revision);
            }, world)) {
                throw new AssertionError("prepared a window with missing second detail");
            } catch (NavigationPlan.PlanningException failure) {
                require(failure.report().status() == Status.MISSING_DATA &&
                            failure.missingRegion().orElseThrow().equals(absent) &&
                            loaded.equals(List.of(104L, 105L)),
                        "the direct opening projects only the second unavailable revision");
            }
            loaded.clear();
            long beforeMiddle = route.report().work();
            var result = route.refine(4, physical, provider, world);
            require(!result.finalStep() && result.detailResidentBytes() > 0 &&
                        result.detailResidentBytes() <= result.detailPeakBytes() &&
                        result.detailPeakBytes() <= physical.limits().maximumLoadBytes() &&
                        result.lookupWork() == route.report().work() - beforeMiddle &&
                        loaded.equals(List.of(104L, 105L)),
                    "bounded detail for only the selected step");
            return result;
        }
    }

    private static void observedStep(Path library) throws Exception {
        try (var refined = refine(library)) {
            var plan = refined.plan();
            var prepared = prepare(plan);
            require(prepared.status() == Status.READY && prepared.phases() == 3,
                    "the plan owns the two local edges and the cross-region port");
            var driver = new ExecutionDriver(4, WORLD, stateAt(104));
            var execution = plan.admit(new Revision(52, 1));
            double step = .25;
            long maximumTicks = (long)(prepared.duration() / step) + prepared.phases() + 1;
            for (long tick = 0;
                 tick < maximumTicks && execution.report().phase() != Phase.COMPLETED; ++tick) {
                var proposal = execution.propose(driver.current, step);
                require(proposal.report().arrival().isEmpty(),
                        "publication alone confirms no arrival");
                require(proposal.command().isPresent(),
                        "regional command at tick " + tick + " " + proposal.report());
                var command = proposal.command().orElseThrow();
                require(command.regionalRevision().orElseThrow().equals(WINDOW),
                        "command carries the checked window");
                var receipt = driver.apply(command, ExecutionDriver.references(execution, command));
                if (tick == 0) {
                    var unqualified =
                        new Receipt(receipt.execution(), receipt.sequence(), receipt.disposition(),
                                    receipt.issue(), receipt.movement(), receipt.observation(),
                                    Optional.of(new Revision(50, 2)));
                    var rejected = execution.acknowledge(unqualified);
                    require(rejected.phase() == Phase.AWAITING_RECEIPT &&
                                rejected.issue() == Issue.INVALID_RECEIPT &&
                                rejected.pendingSequence() == command.sequence(),
                            "wrong window cannot settle the effect");
                }
                var acknowledged = execution.acknowledge(receipt);
                require(acknowledged.phase() == Phase.ACTIVE ||
                            acknowledged.phase() == Phase.COMPLETED,
                        "qualified host observation settles the effect");
            }
            var report = execution.report();
            var arrival = report.arrival().orElseThrow();
            require(report.phase() == Phase.COMPLETED && report.authority() == Authority.FREE &&
                        arrival.equals(driver.current) &&
                        Math.abs(arrival.state().position().x() - 105) < .001 &&
                        !refined.finalStep(),
                    "observed arrival at this step, with more guide steps ahead");
        }
    }

    static Revision windowFor(int index) { return new Revision(WINDOW.identity(), index + 1); }

    static Revision permitFor(int index) { return new Revision(60, index + 1); }

    private static void worldAggregateLimit(Path library) throws Exception {
        MovementValidator validator =
            (body, phase, bounds, work) -> new MovementValidator.Validation(Status.READY, 1);
        RegionalRefinement.Provider provider = (revision, bytes, work) -> region(revision);
        var firstInput = physicalInput(windowFor(0), 4096, 4096);
        var secondInput = physicalInput(windowFor(1), 4096, 4096);
        try (var route = RegionalRoute.open(library, input(SearchStrategy.A_STAR, true, 2),
                                            new Host(false, false, true))) {
            require(finish(route).status() == Status.READY, "guide for the shared world quota");
            long singleWindowPeak;
            try (var world = RegionalWorld.open(WORLD, REST, validator)) {
                require(world.residentBytes() == 0, "a new world has no resident windows");
                try (var first = route.refineInWorld(0, firstInput, provider, world)) {
                    var prepared = prepare(first.plan());
                    require(prepared.status() == Status.READY, "prepare a chargeable first window");
                    singleWindowPeak = BoundPlan.nativeValue(first.plan()).report().peakBytes();
                    long one = world.residentBytes();
                    require(one > 0 && one <= singleWindowPeak,
                            "resident payload fits the measured preparation peak");
                    try (var second = route.refineInWorld(0, secondInput, provider, world)) {
                        require(prepare(second.plan()).status() == Status.READY &&
                                    world.residentBytes() == 2 * one,
                                "two identical resident windows contribute to one ledger");
                    }
                    require(world.residentBytes() == one && prepared.equals(first.plan().report()),
                            "release one window without debiting or retiring the other");
                }
                require(world.residentBytes() == 0,
                        "retiring both windows restores zero residence");
            }
            try (var world = RegionalWorld.open(WORLD, REST, validator, singleWindowPeak)) {
                try (var first = route.refineInWorld(0, firstInput, provider, world)) {
                    var before = prepare(first.plan());
                    require(before.status() == Status.READY, "one window fits the measured cap");
                    long firstBytes = world.residentBytes();
                    try (var second = route.refineInWorld(0, secondInput, provider, world)) {
                        require(prepare(second.plan()).status() == Status.MEMORY_LIMIT,
                                "the second plan must fit alongside the first under the world cap");
                    } catch (NavigationPlan.PlanningException failure) {
                        require(failure.report().status() == Status.MEMORY_LIMIT,
                                "shared world refuses the second window");
                    }
                    require(first.plan().report().equals(before) &&
                                route.report().status() == Status.READY &&
                                world.residentBytes() == firstBytes,
                            "an aggregate refusal preserves the first plan and the route");
                }
                require(world.residentBytes() == 0, "the failed attempt retains no native charge");
                try (var next = route.refineInWorld(0, secondInput, provider, world)) {
                    require(prepare(next.plan()).status() == Status.READY,
                            "closing the first plan restores the same world quota");
                }
                require(world.residentBytes() == 0, "the replacement window returns its charge");
            }
        }
    }

    static RegionalRefinement.Result loadStep(RegionalRoute route, RegionalWorld world, int index,
                                              long loadBytes, DetailKind kind) {
        var window = windowFor(index);
        var result = kind == DetailKind.DECLARED
                         ? route.refineInWorld(index, physicalInput(window, 4096, loadBytes),
                                               (revision, bytes, work) -> region(revision), world)
                         : route.refineGeometry(
                               index, geometryInput(window, loadBytes),
                               (revision, bytes, work) -> nativeRegion(revision, kind), world);
        if (prepare(result.plan()).status() != Status.READY) {
            result.close();
            throw new AssertionError("regional continuation plan failed to prepare");
        }
        return result;
    }

    private static long stage(RegionalRoute route, RegionalWorld world, MovementExecution execution,
                              int index, long sharedLimit, boolean verifyQuota, DetailKind kind) {
        long current = execution.regionalResidentBytes();
        try (var next = loadStep(route, world, index, sharedLimit - current, kind)) {
            long combined = current + next.detailResidentBytes();
            require(next.detailResidentBytes() == current &&
                        current + next.detailPeakBytes() <= sharedLimit &&
                        next.finalStep() == (index == REGIONS - 2),
                    "prepare only the next window under remaining allowance");
            if (verifyQuota) {
                require(execution.stageRegional(next.plan(), permitFor(index), combined - 1) ==
                                Status.MEMORY_LIMIT &&
                            next.plan().report().status() == Status.READY &&
                            execution.regionalResidentBytes() == current,
                        "one byte short preserves both plans and the current window");
            }
            require(execution.stageRegional(next.plan(), permitFor(index), sharedLimit) ==
                            Status.READY &&
                        execution.regionalResidentBytes() == combined,
                    "adopt one successor under the shared quota");
            try {
                next.plan().report();
                throw new AssertionError("staged successor still usable as an independent plan");
            } catch (IllegalStateException expected) {
                require(execution.regionalResidentBytes() == combined,
                        "consumed handle closes without losing its window");
            }
            return next.detailResidentBytes();
        }
    }

    private static void observedContinuation(Path library, DetailKind kind, int first)
        throws Exception {
        int last = REGIONS - 2;
        boolean declared = kind == DetailKind.DECLARED;
        long sharedLimit = declared ? 8192 : 1 << 21;
        MovementValidator validator =
            (body, phase, bounds, work) -> new MovementValidator.Validation(Status.READY, 1);
        try (var world = RegionalWorld.open(library, WORLD, REST, validator, sharedLimit);
             var route = RegionalRoute.open(library, input(SearchStrategy.A_STAR, true, 2),
                                            new Host(false, false, declared ? 1L : 0L))) {
            require(finish(route).status() == Status.READY, "guide for rolling execution");
            try (var initial = loadStep(route, world, first, sharedLimit, kind)) {
                try {
                    world.close();
                    throw new AssertionError("closed world with a live plan");
                } catch (NavigationPlan.PlanningException failure) {
                    require(failure.report().status() == Status.AUTHORITY_UNRESOLVED,
                            "plan retains the shared validator");
                }
                var identity = new Revision(53, 1);
                var execution = initial.plan().admit(identity);
                var start = declared ? stateAt(100 + first) : tileState(2 * first + .5, kind);
                var driver = new ExecutionDriver(4, WORLD, start);
                int current = first;
                long nextBytes = 0;
                int transfers = 0;
                for (int tick = 0; tick < 32 * (last - first + 1) &&
                                   execution.report().phase() != Phase.COMPLETED;
                     ++tick) {
                    var proposal = execution.propose(driver.current, .25);
                    require(proposal.report().arrival().isEmpty(), "no intermediate arrival");
                    var command = proposal.command().orElseThrow();
                    boolean transfer = command.kind() == CommandKind.TRANSITION &&
                                       command.regionalContinuation().isPresent();
                    require(command.execution().equals(identity) &&
                                command.regionalRevision().orElseThrow().equals(
                                    windowFor(transfer ? current + 1 : current)),
                            "all windows use the original authority and exact revisions");
                    if (command.regionalContinuation().isPresent()) {
                        require(command.regionalContinuation().orElseThrow().equals(
                                    permitFor(current + 1)),
                                "both frontier and transfer carry the successor permit");
                    }
                    var receipt =
                        driver.apply(command, ExecutionDriver.references(execution, command));
                    if (transfer && transfers == 0) {
                        long occupied = execution.regionalResidentBytes();
                        var wrong = new Receipt(
                            receipt.execution(), receipt.sequence(), receipt.disposition(),
                            receipt.issue(), receipt.movement(), receipt.observation(),
                            receipt.regionalRevision(), Optional.of(permitFor(current + 2)));
                        var rejected = execution.acknowledge(wrong);
                        require(rejected.phase() == Phase.AWAITING_RECEIPT &&
                                    rejected.issue() == Issue.INVALID_RECEIPT &&
                                    execution.regionalResidentBytes() == occupied,
                                "wrong permit leaves both windows in place");
                    }
                    var accepted = execution.acknowledge(receipt);
                    require(accepted.phase() == Phase.ACTIVE || accepted.phase() == Phase.COMPLETED,
                            "each effect is settled once by the original authority");
                    if (tick == 0) {
                        try (var disconnected =
                                 loadStep(route, world, last,
                                          sharedLimit - initial.detailResidentBytes(), kind)) {
                            require(execution.stageRegional(disconnected.plan(), permitFor(last),
                                                            sharedLimit) == Status.INVALID &&
                                        disconnected.plan().report().status() == Status.READY,
                                    "an incompatible anchor leaves its successor unconsumed");
                        }
                        nextBytes =
                            stage(route, world, execution, current + 1, sharedLimit, true, kind);
                    }
                    if (transfer) {
                        current++;
                        transfers++;
                        require(execution.regionalResidentBytes() == nextBytes &&
                                    driver.current.owner().orElseThrow().equals(identity),
                                "receipt retires the old window without releasing authority");
                        if (current < last) {
                            nextBytes = stage(route, world, execution, current + 1, sharedLimit,
                                              false, kind);
                            if (current + 1 == last) {
                                route.close();
                            }
                        }
                    }
                }
                var report = execution.report();
                double goal = declared ? 100 + last + 1 : 2 * (last + 1) + .5;
                require(transfers == last - first && report.phase() == Phase.COMPLETED &&
                            report.authority() == Authority.FREE &&
                            report.arrival().orElseThrow().equals(driver.current) &&
                            Math.abs(driver.current.state().position().x() - goal) < .001,
                        "all transfers and one final arrival observed after closing the guide");
            }
        }
    }

    static State withLateralOffset(State state, double offset) {
        var point = state.position();
        return new State(new Vec3(point.x(), point.y(), point.z() + offset), state.velocity(),
                         state.support(), state.hostState());
    }

    static void reachFrontier(MovementExecution execution, ExecutionDriver host, double offset) {
        require(execution.regionalFrontier().isEmpty(), "a staged window alone gives no frontier");
        for (int tick = 0; tick < 32; tick++) {
            var command = execution.propose(host.current, .25).command().orElseThrow();
            boolean frontier =
                command.kind() == CommandKind.ADVANCE && command.regionalContinuation().isPresent();
            var receipt = host.apply(
                command, ExecutionDriver.references(execution, command),
                state -> frontier && offset != 0 ? withLateralOffset(state, offset) : state);
            var report = execution.acknowledge(receipt);
            require(report.phase() == Phase.ACTIVE && report.arrival().isEmpty(),
                    "settled effect before transfer");
            if (frontier) {
                require(execution.regionalFrontier().orElseThrow().recoveryNeeded() ==
                            (offset != 0),
                        "the binding describes the last settled observation");
                return;
            }
            require(execution.regionalFrontier().isEmpty(),
                    "only the settled last phase exposes the frontier");
        }
        throw new AssertionError("no regional frontier");
    }

    private static void acceptRenewal(MovementExecution execution, ExecutionDriver host,
                                      Revision renewed, Revision old, long resident, double goal) {
        var original = host.current;
        var before = execution.report();
        var proposal = execution.proposeRegionalContinuation(original, renewed);
        var command = proposal.command().orElseThrow();
        require(command.kind() == CommandKind.TRANSITION && command.before().equals(original) &&
                    command.phase().initial().equals(original.state()) &&
                    command.regionalContinuation().orElseThrow().equals(renewed) &&
                    command.execution().equals(original.owner().orElseThrow()) &&
                    proposal.report().work() > before.work() &&
                    execution.regionalFrontier().isEmpty(),
                "same authority prepares the real pose under its existing grant");
        var duplicate = execution.proposeRegionalContinuation(original, renewed);
        require(duplicate.command().isEmpty() &&
                    duplicate.report().pendingSequence() == command.sequence(),
                "renewal while awaiting a receipt does not republish");
        var receipt = host.apply(command, null);
        var obsolete = new Receipt(receipt.execution(), receipt.sequence(), receipt.disposition(),
                                   receipt.issue(), receipt.movement(), receipt.observation(),
                                   receipt.regionalRevision(), Optional.of(old));
        var rejected = execution.acknowledge(obsolete);
        require(rejected.phase() == Phase.AWAITING_RECEIPT &&
                    rejected.issue() == Issue.INVALID_RECEIPT &&
                    execution.regionalResidentBytes() == resident,
                "old permit cannot settle the renewed effect");
        var settled = execution.acknowledge(receipt);
        require(settled.phase() == Phase.ACTIVE && settled.elapsed() == before.elapsed() &&
                    execution.regionalResidentBytes() < resident &&
                    host.current.owner().equals(original.owner()),
                "renewed receipt retires the old window and preserves authority and clock");
        for (int tick = 0; tick < 32 && execution.report().phase() != Phase.COMPLETED; tick++) {
            var next = execution.propose(host.current, .25).command().orElseThrow();
            require(next.execution().equals(command.execution()),
                    "suffix stays under the original execution");
            execution.acknowledge(host.apply(next, ExecutionDriver.references(execution, next)));
        }
        var arrival = execution.report().arrival().orElseThrow();
        require(arrival.equals(host.current) && arrival.owner().isEmpty() &&
                    Math.abs(arrival.state().position().x() - goal) < .001 &&
                    Math.abs(arrival.state().position().z() - .5) < .001,
                "observed renewal reconnects the suffix and original destination");
    }

    private static void rejectRenewal(MovementExecution execution, ExecutionDriver host,
                                      RenewalCase scenario, Revision renewed, long resident) {
        var actual = host.current;
        var observed = scenario == RenewalCase.STALE
                           ? new Observation(actual.body(), actual.source(), actual.version() - 1,
                                             actual.time(), actual.state(), actual.owner())
                           : actual;
        var proposal = execution.proposeRegionalContinuation(observed, renewed);
        var report = proposal.report();
        if (scenario == RenewalCase.REVOKED) {
            var command = proposal.command().orElseThrow();
            require(command.regionalContinuation().orElseThrow().equals(renewed),
                    "host receives the offered permit");
            report = execution.acknowledge(new Receipt(command.execution(), command.sequence(),
                                                       Disposition.DECLINED, Issue.NONE,
                                                       Status.READY, Optional.of(actual)));
            require(report.issue() == Issue.DECLINED,
                    "revocation declines the effect before applying it");
        } else {
            require(proposal.command().isEmpty() &&
                        (scenario == RenewalCase.STALE ? report.issue() == Issue.STALE_OBSERVATION
                                                       : report.issue() == Issue.MOVEMENT_FAILURE &&
                                                             report.movement() == Status.REFUSED),
                    "stale observations and unreachable geometry have distinct refusals");
        }
        require(report.phase() == Phase.NEEDS_INTERRUPTION &&
                    report.authority() == Authority.OWNED &&
                    execution.regionalResidentBytes() == resident &&
                    execution.regionalFrontier().isEmpty(),
                "refusal keeps the owner and both windows until a stop is observed");
        var stop = execution.propose(host.current, .25).command().orElseThrow();
        require(stop.kind() == CommandKind.INTERRUPT && stop.regionalContinuation().isEmpty(),
                "stop request uses the existing authority without the refused permit");
        var stopped = execution.acknowledge(host.apply(stop, null));
        require(stopped.phase() == Phase.INTERRUPTED && stopped.authority() == Authority.FREE &&
                    stopped.arrival().isEmpty() && host.current.owner().isEmpty() &&
                    host.current.state().velocity().equals(REST) &&
                    execution.regionalResidentBytes() == 0,
                "actual stop receipt releases the owner and detail without claiming arrival");
    }

    private static void regionalRenewal(Path library, DetailKind kind, RenewalCase scenario)
        throws Exception {
        int first = REGIONS - 3;
        long sharedLimit = 1 << 21;
        MovementValidator validator =
            (body, phase, bounds, work) -> new MovementValidator.Validation(Status.READY, 1);
        try (var world = RegionalWorld.open(library, WORLD, REST, validator);
             var route = RegionalRoute.open(library, input(SearchStrategy.A_STAR, true, 2),
                                            new Host(false, false, 0L))) {
            require(finish(route).status() == Status.READY, "guide for regional renewal");
            try (var initial = loadStep(route, world, first, sharedLimit, kind)) {
                var execution = initial.plan().admit(new Revision(54, 1));
                var host = new ExecutionDriver(4, WORLD, tileState(2 * first + .5, kind));
                stage(route, world, execution, first + 1, sharedLimit, false, kind);
                route.close();
                boolean observeAfterReceipt =
                    kind == DetailKind.VOLUME && scenario == RenewalCase.SMALL;
                double offset = scenario == RenewalCase.LARGE ? 5 : .02;
                reachFrontier(execution, host, observeAfterReceipt ? 0 : offset);
                if (observeAfterReceipt) {
                    var settled = host.current;
                    host.current = new Observation(
                        settled.body(), settled.source(), settled.version() + 1, settled.time(),
                        withLateralOffset(settled.state(), offset), settled.owner());
                }
                var old = execution.regionalFrontier().orElseThrow().permit();
                require(old.equals(permitFor(first + 1)),
                        "settled frontier exposes the staged permit");
                var renewed = new Revision(old.identity(), old.revision() + 1);
                long resident = execution.regionalResidentBytes();
                if (scenario == RenewalCase.SMALL) {
                    acceptRenewal(execution, host, renewed, old, resident, 2 * (first + 2) + .5);
                } else {
                    rejectRenewal(execution, host, scenario, renewed, resident);
                }
            }
        }
    }

    private static void coordinatedTransfer(DetailKind kind, TransferCase scenario) {
        int first = REGIONS - 3, nextIndex = first + 1;
        long limit = 1 << 21;
        var regional = permitFor(nextIndex);
        var coordination = new Revision(991, 1);
        MovementValidator validator =
            (body, phase, bounds, work) -> new MovementValidator.Validation(Status.READY, 1);
        try (var world = RegionalWorld.open(WORLD, REST, validator);
             var route = RegionalRoute.open(input(SearchStrategy.A_STAR, true, 2),
                                            new Host(false, false, 0L))) {
            require(finish(route).status() == Status.READY, "guide for coordinated transfer");
            try (var start = loadStep(route, world, first, limit, kind);
                 var next = loadStep(route, world, nextIndex, limit, kind)) {
                double duration = next.plan().phase(0).orElseThrow().duration();
                var execution = start.plan().admit(new Revision(53, 1));
                long one = execution.regionalResidentBytes();
                long both = one + next.detailResidentBytes();
                require(execution.stageCoordinatedRegional(next.plan(), regional, both - 1) ==
                                Status.MEMORY_LIMIT &&
                            next.plan().report().status() == Status.READY &&
                            execution.regionalResidentBytes() == one,
                        "a short grant preserves the incoming plan");
                require(execution.stageCoordinatedRegional(next.plan(), regional, both) ==
                                Status.READY &&
                            execution.regionalResidentBytes() == both,
                        "coordination stages the successor with both roots retained");
                try {
                    next.plan().report();
                    throw new AssertionError("Consumed coordinated successor was left open");
                } catch (IllegalStateException expected) {
                    require(execution.regionalResidentBytes() == both, "transfer keeps both roots");
                }
                route.close();
                var host = new ExecutionDriver(4, WORLD, tileState(2 * first + .5, kind));
                boolean renew = scenario == TransferCase.RENEWED_UNKNOWN;
                reachFrontier(execution, host, renew ? .02 : 0);
                Optional<Revision> renewed =
                    renew ? Optional.of(new Revision(regional.identity(), regional.revision() + 1))
                          : Optional.empty();
                var before = host.current;
                var permit = new PhaseCoordination.Permit(
                    coordination, new Revision(992, 1), new Revision(993, 1), before.body(),
                    before.version() - (scenario == TransferCase.STALE ? 1 : 0), before.time(),
                    duration, List.of(), new PhaseCoordination.Limits(0, 0, 0));
                if (scenario == TransferCase.MISSING || scenario == TransferCase.STALE) {
                    var proposal = scenario == TransferCase.MISSING
                                       ? execution.propose(before, .25)
                                       : execution.proposeCoordinatedRegionalContinuation(
                                             before, permit, renewed);
                    Status expected =
                        scenario == TransferCase.MISSING ? Status.REFUSED : Status.STALE;
                    require(proposal.command().isEmpty() &&
                                proposal.report().movement() == expected &&
                                host.current.equals(before),
                            "missing or stale proof cannot publish a transfer");
                    stopCoordinatedTransfer(execution, host, both);
                } else {
                    settleCoordinatedTransfer(execution, host, permit, renewed.orElse(regional),
                                              renewed, windowFor(nextIndex), both, scenario);
                }
                require(world.residentBytes() == 0, "settled route retires shared memory");
            }
        }
    }

    static void stopCoordinatedTransfer(MovementExecution execution, ExecutionDriver host,
                                        long resident) {
        require(execution.regionalResidentBytes() == resident, "retain both windows until stop");
        var stop = execution.propose(host.current, .25).command().orElseThrow();
        require(stop.kind() == CommandKind.INTERRUPT &&
                    execution.acknowledge(host.apply(stop, null)).phase() == Phase.INTERRUPTED &&
                    host.current.owner().isEmpty() && execution.regionalResidentBytes() == 0,
                "only the observed interruption releases the two windows");
    }

    private static void settleCoordinatedTransfer(MovementExecution execution, ExecutionDriver host,
                                                  PhaseCoordination.Permit permit,
                                                  Revision regional, Optional<Revision> renewed,
                                                  Revision window, long resident,
                                                  TransferCase scenario) {
        try (var protection = PermitProtection.open(permit.revision().identity(), 4096)) {
            var before = host.current;
            require(protection.offer(permit, before).status() == Status.READY,
                    "offer protection for the exact observation");
            var proposal =
                execution.proposeCoordinatedRegionalContinuation(before, permit, renewed);
            var command = proposal.command().orElseThrow();
            require(command.kind() == CommandKind.TRANSITION &&
                        command.execution().equals(before.owner().orElseThrow()) &&
                        command.before().equals(before) &&
                        command.phase().initial().equals(before.state()) &&
                        command.coordination().orElseThrow().equals(permit.revision()) &&
                        command.regionalContinuation().orElseThrow().equals(regional) &&
                        command.regionalRevision().orElseThrow().equals(window),
                    "the host receives the observed boundary and both permits for one command");
            if (scenario == TransferCase.REVOKED) {
                protection.revoke(permit.revision());
                require(protection.commit(execution, command, before, 1).status() != Status.READY,
                        "withdrawal blocks publication");
                var declined =
                    new Receipt(command.execution(), command.sequence(), Disposition.DECLINED,
                                Issue.MOVEMENT_FAILURE, Status.STALE, Optional.of(before));
                require(execution.acknowledge(declined).phase() == Phase.NEEDS_INTERRUPTION &&
                            host.current.equals(before),
                        "host refusal preserves the actual observation");
                stopCoordinatedTransfer(execution, host, resident);
                return;
            }
            require(protection.commit(execution, command, before, 1).state() ==
                        PermitProtection.State.COMMITTED,
                    "commit protection before applying the checked regional permit");
            var applied = host.apply(command, null);
            if (scenario == TransferCase.RENEWED_UNKNOWN) {
                var unknown =
                    new Receipt(command.execution(), command.sequence(), Disposition.UNKNOWN,
                                Issue.OUTCOME_UNKNOWN, Status.READY, Optional.empty());
                require(execution.acknowledge(unknown).authority() == Authority.UNKNOWN &&
                            execution.regionalResidentBytes() == resident &&
                            protection.read().protectedUntil().isPresent(),
                        "unknown receipt retains both leases and the permit");
            }
            var wrong = new Receipt(applied.execution(), applied.sequence(), applied.disposition(),
                                    applied.issue(), applied.movement(), applied.observation(),
                                    applied.regionalRevision(), applied.regionalContinuation(),
                                    Optional.empty());
            var refused = execution.acknowledge(wrong);
            require(refused.phase() == Phase.AWAITING_RECEIPT &&
                        refused.issue() == Issue.INVALID_RECEIPT &&
                        execution.regionalResidentBytes() == resident,
                    "a receipt without the coordination stamp settles neither lease");
            require(execution.acknowledge(applied).phase() == Phase.ACTIVE &&
                        execution.regionalResidentBytes() < resident,
                    "the matching receipt retires the outgoing window");
            boolean settled = false;
            for (int tick = 0; tick < 32 && execution.report().phase() != Phase.COMPLETED; tick++) {
                var advance = execution.propose(host.current, .25).command().orElseThrow();
                require(settled ? advance.coordination().isEmpty()
                                : advance.coordination().orElseThrow().equals(permit.revision()),
                        "the incoming protected phase carries the permit");
                var receipt = host.apply(advance, ExecutionDriver.references(execution, advance));
                if (!settled && advance.phaseFinal()) {
                    require(
                        protection.complete(execution, advance, host.current, .001, .001).state() ==
                            PermitProtection.State.IDLE,
                        "the observed endpoint settles protection");
                    settled = true;
                }
                execution.acknowledge(receipt);
            }
            require(settled && execution.report().arrival().orElseThrow().equals(host.current) &&
                        Math.abs(host.current.state().position().x() - (2 * (REGIONS - 1) + .5)) <
                            .001,
                    "same authority completes the protected phase and reaches the destination");
        }
    }

    private static void foreignWorld(Path library) throws Exception {
        RegionalWorld foreign = () -> {
            throw new AssertionError("native backend must not operate an unrelated world");
        };
        try {
            foreign.residentBytes();
            throw new AssertionError("An unrelated world reported native residency");
        } catch (UnsupportedOperationException expected) {
            require(expected.getMessage().contains("RGN world"),
                    "foreign residency is explicitly unavailable");
        }
        RegionalRefinement.Provider declared = (revision, transfer, work) -> {
            throw new AssertionError("foreign world refused before declared provider");
        };
        RegionalGeometry.Provider geometry = (revision, transfer, work) -> {
            throw new AssertionError("foreign world refused before geometry provider");
        };
        var input = input(SearchStrategy.A_STAR, true, 2);
        var physical = physicalInput(4096);
        try (var route = RegionalRoute.open(library, input, new Host(false, false))) {
            var before = route.report();
            var repair = new RegionalRoute.RepairSettings(new Revision(51, 1), new Revision(52, 1),
                                                          physical, 4, 4096);
            for (Runnable attempt :
                 new Runnable[] {()
                                     -> route.refineInWorld(0, physical, declared, foreign),
                                 ()
                                     -> route.refineGeometry(0, physical, geometry, foreign),
                                 ()
                                     -> RegionalRoute.openRepair(input, new Host(false, false),
                                                                 repair, foreign)}) {
                try {
                    attempt.run();
                    throw new AssertionError("foreign world accepted by native backend");
                } catch (IllegalArgumentException expected) {
                    require(expected.getMessage().contains("native backend"),
                            "foreign world has an explicit capability diagnostic");
                }
            }
            require(route.report().equals(before),
                    "foreign world refusals preserve guide, grant and owner");
        }
    }

    private static void queryContract(Path library) throws Exception {
        NativeLibrary.load(library);
        for (var strategy : SearchStrategy.values()) {
            var host = new Host(false, false);
            var built = NativeRegionalRouteQuery.open(input(strategy, true, 2), host);
            try (var query = built.query().orElseThrow()) {
                var report = query.advance(32);
                require(report.search().status() == SearchQuery.Phase.FOUND &&
                            report.search().pathSize() == REGIONS &&
                            report.search().cost() == REGIONS - 1,
                        "same public topology selects the optimal action under " + strategy);
                var step = query.resolve(0, WINDOW, 0);
                require(step.status() == Status.READY &&
                            step.step().orElseThrow().port().orElseThrow().model()
                                .equals(new Revision(FIRST_ACTION + 1, 1)) &&
                            host.anchorCalls == 2 && host.portCalls == 1,
                        "the kernel builds the public cubic port during the selected lookup");
                require(query.publishRevision(new Revision(TOPOLOGY.identity(), 2)) == Status.READY &&
                            query.report().search().status() == SearchQuery.Phase.STALE &&
                            query.resolve(0, WINDOW, 0).status() == Status.STALE &&
                            host.portCalls == 1,
                        "revision publication retires access to every cached result");
            }
        }
        var base = input(SearchStrategy.A_STAR, true, 2);
        var limits = base.limits();
        var invalid = new Input(base.topology(), base.start(), base.goal(), base.body(),
                                base.strategy(), true,
                                new Limits(limits.work(), limits.maximumStates(),
                                           limits.maximumQueuedEntries(), limits.maximumSearchBytes(),
                                           2, 0, limits.maximumPathBytes()));
        var refused = NativeRegionalRouteQuery.open(invalid, new Host(false, false));
        require(refused.status() == Status.MEMORY_LIMIT && refused.query().isEmpty() &&
                    refused.work() == 0, "bounded edge capacity is admitted before querying the host");
        try (var query = NativeRegionalRouteQuery.open(
                 base, new Host(false, true)).query().orElseThrow()) {
            query.advance(32);
            require(query.resolve(0, WINDOW, 0).status() == Status.MISSING_DATA,
                    "port refusal keeps its status without producing a step");
        }
        var throwing = new Host(false, false);
        var failure = new IllegalStateException("host port failed");
        try (var query = NativeRegionalRouteQuery.open(base, throwing).query().orElseThrow()) {
            query.advance(32);
            throwing.portFailure = failure;
            try {
                query.resolve(0, WINDOW, 0);
                throw new AssertionError("expected the original host exception");
            } catch (IllegalStateException caught) {
                require(caught == failure, "lookup preserves the original exception");
            }
            throwing.portFailure = null;
            require(query.resolve(0, WINDOW, 0).status() == Status.READY,
                    "a failed lookup does not close the query or lose the path");
            var refusedThread = new AtomicReference<Throwable>();
            Thread other = new Thread(() -> {
                try {
                    query.close();
                } catch (RuntimeException caught) {
                    refusedThread.set(caught);
                }
            });
            other.start();
            other.join();
            require(refusedThread.get() instanceof WrongThreadException &&
                        query.report().search().status() == SearchQuery.Phase.FOUND,
                    "a foreign thread cannot close the search owner");
        }
        System.out.println("JNI regional query: search, bounded pages, declared ports and revisions");
    }

    public static void main(String[] args) throws Exception {
        var library = Path.of(args[0]);
        if (args.length > 1 && args[1].equals("jni-query")) {
            queryContract(library);
            return;
        }
        if (args.length == 2)
            BindingPackageContract.verifyPackage(args);
        foreignWorld(library);
        physicalSettings(library);
        profiledRefinement(library);
        undeclaredCatalogueIdentity(library);
        RegionalCatalogueContract.run();
        RegionalPeerTransferContract.run(library);
        regionalSearch(library);
        regionalDomains(library);
        journey(library, SearchStrategy.A_STAR);
        journey(library, SearchStrategy.DIJKSTRA);
        refusal(library, input(SearchStrategy.A_STAR, true, 0), new Host(true, false),
                Status.NO_PATH);
        refusal(library, input(SearchStrategy.A_STAR, false, 0), new Host(true, false),
                Status.MISSING_DATA);
        refusal(library, input(SearchStrategy.A_STAR, true, 1), new Host(false, false),
                Status.MEMORY_LIMIT);
        try (var route = RegionalRoute.open(library, input(SearchStrategy.A_STAR, true, 2),
                                            new Host(false, true))) {
            require(finish(route).status() == Status.READY &&
                        route.resolve(0, WINDOW, 0).status() == Status.MISSING_DATA,
                    "a missing port is an explicit detail refusal");
            long before = route.report().work();
            try (var ignored = route.refine(0, physicalInput(4096), (revision, bytes, work) -> {
                throw new AssertionError("An unresolved port must not load detail");
            }, (body, phase, bounds, work) -> {
                throw new AssertionError("An unresolved port must not validate detail");
            })) {
                throw new AssertionError("Refinement without a port");
            } catch (NavigationPlan.PlanningException failure) {
                require(failure.report().status() == Status.MISSING_DATA
                            && failure.missingRegion().isEmpty()
                            && failure.report().work() == route.report().work() - before
                            && failure.report().work() == 9,
                        "a refused lookup reports its credits without charging physical work");
            }
        }
        observedStep(library);
        worldAggregateLimit(library);
        observedContinuation(library, DetailKind.DECLARED, REGIONS - 4);
        observedContinuation(library, DetailKind.GROUND, REGIONS - 4);
        observedContinuation(library, DetailKind.VOLUME, 0);
        regionalRenewal(library, DetailKind.GROUND, RenewalCase.SMALL);
        regionalRenewal(library, DetailKind.VOLUME, RenewalCase.SMALL);
        regionalRenewal(library, DetailKind.VOLUME, RenewalCase.LARGE);
        regionalRenewal(library, DetailKind.GROUND, RenewalCase.STALE);
        regionalRenewal(library, DetailKind.VOLUME, RenewalCase.REVOKED);
        coordinatedTransfer(DetailKind.GROUND, TransferCase.APPLIED);
        for (var scenario : TransferCase.values())
            coordinatedTransfer(DetailKind.VOLUME, scenario);
        RegionalRestartContract.run(library);
        RegionalRepairContract.run();
        guideRegistry();
        System.out.println(
            "Regional Java: rolling transfers, renewal, observed stops and departures toward the original goal");
    }
}

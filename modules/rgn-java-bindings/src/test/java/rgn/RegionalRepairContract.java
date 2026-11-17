// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.List;
import java.util.Optional;
import rgn.RegionalRouteContract.DetailKind;
import rgn.RegionalRouteContract.Host;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.MovementValidator;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.regional.RegionalGeometry;
import rgn.navigation.regional.RegionalRefinement;
import rgn.navigation.regional.RegionalRefinementInput;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.regional.RegionalRoute.AnchorLookup;
import rgn.navigation.regional.RegionalRoute.Evaluation;
import rgn.navigation.regional.RegionalRoute.Expansion;
import rgn.navigation.regional.RegionalRoute.Input;
import rgn.navigation.regional.RegionalRoute.Limits;
import rgn.navigation.regional.RegionalRoute.Port;
import rgn.navigation.regional.RegionalRoute.PortLookup;
import rgn.navigation.regional.RegionalRoute.RepairSettings;
import rgn.navigation.regional.RegionalRoute;
import rgn.navigation.regional.RegionalWorld;
import rgn.navigation.search.SearchStrategy;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.search.SearchRegistry;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.RegionalRouteContract.FIRST_ACTION;
import static rgn.RegionalRouteContract.PHYSICAL_SEARCH;
import static rgn.RegionalRouteContract.REFINEMENT_PROFILE;
import static rgn.RegionalRouteContract.REGIONS;
import static rgn.RegionalRouteContract.REST;
import static rgn.RegionalRouteContract.WORLD;
import static rgn.RegionalRouteContract.finish;
import static rgn.RegionalRouteContract.geometryInput;
import static rgn.RegionalRouteContract.nativeRegion;
import static rgn.RegionalRouteContract.prepare;
import static rgn.RegionalRouteContract.tileState;

final class RegionalRepairContract {
    private static final int START = REGIONS - 3;
    private static final int FAILED_STEP = START + 1;
    private static final int GOAL = REGIONS - 1;
    private static final long BODY = 4;
    private static final long WORK = 4_000_000;
    private static final long WINDOW_BYTES = 1 << 21;
    private static final Revision FIRST_WINDOW = new Revision(50, 1);
    private static final Revision NEXT_WINDOW = new Revision(50, 2);
    private static final Revision EXECUTION = new Revision(54, 1);
    private static final Revision PERMIT = new Revision(60, 1);

    private RegionalRepairContract() {}

    private static final class Topology implements RegionalRoute.Host {
        private final Host guide = new Host(false, false, 0L);

        @Override
        public Evaluation evaluate(long state, long availableWork) {
            return guide.evaluate(state, availableWork);
        }

        @Override
        public Expansion expand(long state, long capacity, long availableWork) {
            return guide.expand(state, capacity, availableWork);
        }

        @Override
        public AnchorLookup anchor(long state, long availableWork) {
            return guide.anchor(state, availableWork);
        }

        @Override
        public PortLookup port(long from, long target, long action, long availableWork) {
            long parallel = FIRST_ACTION + 2 * from;
            require(target == from + 1 && (action == parallel || action == parallel + 1),
                "exact directed arc identity");
            double range = from == FAILED_STEP && action == parallel + 1 ? .125 : 4;
            var movement = new CubicMovement(new Revision(action, 1), 2, 4, range, 2, 0, 2, 0, 0, 0,
                MovementMetric.SPATIAL, Contact.ENDPOINT_SUPPORT, EndpointSupport.ANY);
            return new PortLookup(Status.READY, Optional.of(new Port(1, 0, movement)), 1);
        }
    }

    private static void require(boolean condition, String detail) {
        if (!condition) {
            throw new AssertionError(detail);
        }
    }

    private static RegionalRoute open(RegionalWorld world, long maximumExclusions) {
        return open(world, maximumExclusions, null, new Revision(71, 1));
    }

    private static RegionalRoute open(RegionalWorld world, long maximumExclusions,
                                      NavigationProfile profile, Revision configuration) {
        return open(world, maximumExclusions, profile, configuration, Optional.empty());
    }

    private static RegionalRoute open(RegionalWorld world, long maximumExclusions,
                                      NavigationProfile profile, Revision configuration,
                                      Optional<SearchRegistry> search) {
        var route = RegionalRoute.openRepair(
            guideInput(), new Topology(),
            settings(maximumExclusions, profile, configuration, search), world);
        if (finish(route).status() != Status.READY) {
            route.close();
            throw new AssertionError("open the repair guide");
        }
        return route;
    }

    private static Input guideInput() {
        var common = RegionalRouteContract.input(SearchStrategy.DIJKSTRA, true, 2);
        var limits = common.limits();
        return new Input(common.topology(), START, GOAL, BODY, common.strategy(), common.complete(),
                         new Limits(WORK, limits.maximumStates(), limits.maximumQueuedEntries(),
                                    limits.maximumSearchBytes(), limits.maximumEdgesPerExpansion(),
                                    limits.maximumEdgeBytes(), limits.maximumPathBytes()));
    }

    private static RepairSettings settings(long maximumExclusions, NavigationProfile profile,
                                           Revision configuration,
                                           Optional<SearchRegistry> search) {
        var base = geometryInput(FIRST_WINDOW, WINDOW_BYTES);
        var p = base.limits();
        var explicit = new RegionalRefinement(base.world(), base.window(), base.gravity(),
            base.settings(),
            new RegionalRefinement.Limits(WORK, p.maximumLookupBytes(), p.maximumTransferBytes(),
                p.maximumLoadBytes(), p.searchStates(), p.queueEntries(), p.searchBytes(),
                p.pathBytes(), p.checkBytes(), p.sequencePhases(), p.sequenceScratchBytes(),
                p.sequenceBytes(), p.samplingBytes()));
        RegionalRefinementInput physical =
            profile == null
                ? explicit
                : new RegionalRefinement.Profiled(base.world(), base.window(), base.gravity(),
                                                  profile, explicit.windowLimits(), search);
        return new RepairSettings(new Revision(70, 1), configuration, physical, maximumExclusions,
                                  4096);
    }

    private static void capturedGuide(RegionalWorld world) {
        String key = "host.repair-guide";
        var factory = new DelegatingSearchFixture();
        factory.key = "rgn.dijkstra";
        var input = RegionalRouteContract.registered(guideInput(), key, key.length(), WORK);
        var settings = settings(1, null, new Revision(71, 1), Optional.empty());
        try (var registry = RegionalRouteContract.searchRegistry(key, factory)) {
            var invalid =
                new RepairSettings(input.topology(), settings.configuration(), settings.physical(),
                                   settings.maximumExclusions(), settings.maximumExclusionBytes());
            try (var unexpected =
                     RegionalRoute.openRepair(input, new Topology(), invalid, world, registry)) {
                throw new AssertionError("Accepted a repair with the topology's identity");
            } catch (PlanningException failure) {
                require(failure.report().status() == Status.INVALID &&
                            failure.report().work() == 2L * key.length() && factory.created == 0,
                        "setup refusal preserves the key debit without opening a search");
            }
            try (var route =
                     RegionalRoute.openRepair(input, new Topology(), settings, world, registry)) {
                var guide = finish(route);
                require(guide.status() == Status.READY && factory.created == 1,
                        "the repair guide uses the selected registry");
                var revision = guide.topology();
                var next = new Revision(revision.identity(), revision.revision() + 1);
                require(route.publishRevision(next) == Status.READY &&
                            route.copyPath().status() == Status.STALE,
                        "a new topology invalidates the old custom guide");
                require(route.restartRepair(START).status() == Status.PLANNING &&
                            factory.created == 2 && factory.closed == 1,
                        "restart replaces the query under the same registered strategy");
                require(finish(route).status() == Status.READY &&
                            route.report().work() > guide.work(),
                        "new topology spends the original guide grant");
                try (var window = route.refineRepairGeometry(
                         0, NEXT_WINDOW,
                         (region, bytes, work) -> nativeRegion(region, DetailKind.VOLUME))) {
                    require(prepare(window.plan()).status() == Status.READY && factory.created == 2,
                            "physical refinement keeps its independent registry");
                }
            }
            require(factory.closed == 2 && registry.inspect().liveJavaQueries() == 0,
                    "all registered guide queries were retired");
        }
    }

    private static void capturedSearch(RegionalWorld world) {
        var factory = new DelegatingSearchFixture();
        factory.key = "rgn.dijkstra";
        try (var registry = RegionalRouteContract.physicalRegistry(factory);
             var profile =
                 RegionalRouteContract.refinementProfile(2048, PHYSICAL_SEARCH, Domain.VOLUME)) {
            try (var unexpected = open(world, 1, profile, REFINEMENT_PROFILE)) {
                throw new AssertionError("Repair captured an unavailable physical strategy");
            } catch (PlanningException refusal) {
                require(refusal.report().status() == Status.UNSUPPORTED &&
                            refusal.report().work() == 0,
                        "unknown strategy refuses before the global repair search begins");
            }
            try (var route = open(world, 1, profile, REFINEMENT_PROFILE, Optional.of(registry))) {
                require(factory.created == 0,
                        "building the repair guide does not delegate physical search");
                try {
                    registry.close();
                    throw new AssertionError("Released a registry retained by a repair guide");
                } catch (SearchException refusal) {
                    require(refusal.status() == Status.AUTHORITY_UNRESOLVED,
                            "repair retains the same registry owner as local contexts");
                }
                for (var revision : List.of(FIRST_WINDOW, NEXT_WINDOW)) {
                    try (var result = route.refineRepairGeometry(
                             0, revision,
                             (region, bytes, work) -> nativeRegion(region, DetailKind.VOLUME))) {
                        require(prepare(result.plan()).status() == Status.READY,
                                "each repair window uses the captured physical registry");
                    }
                }
                require(factory.created == 2 && factory.closed == 2,
                        "separate queries retire once under the same registry");
            }
            registry.close();
        }
    }

    private static void expectRefusal(
        RegionalRoute route, RegionalGeometry.Provider provider, Status expected) {
        try (var ignored = route.refineRepairGeometry(1, NEXT_WINDOW, provider)) {
            throw new AssertionError("refinement should have returned " + expected);
        } catch (PlanningException failure) {
            require(
                failure.report().status() == expected, "refinement refusal: " + failure.report());
        }
    }

    private static void selectParallel(RegionalRoute route, RegionalGeometry.Provider provider) {
        var preferred = route.copyPath().path();
        long before = route.report().work();
        try (var blocked = route.refineRepairGeometry(1, NEXT_WINDOW, provider)) {
            require(blocked.detailPeakBytes() <= WINDOW_BYTES && blocked.lookupWork() == 10
                    && route.report().work() > before + blocked.lookupWork()
                    && blocked.plan().report().work() == route.report().work(),
                "lookup is part of the shared route grant, alongside physical preparation");
            if (blocked.plan().report().status() == Status.PLANNING) {
                require(route.exclude(blocked.plan()).status() == Status.INVALID,
                    "unfinished search is no proof");
            }
            require(prepare(blocked.plan()).status() == Status.NO_PATH,
                "preferred port fails physical search");
            expectRefusal(route, provider, Status.AUTHORITY_UNRESOLVED);
            var excluded = route.exclude(blocked.plan());
            require(excluded.status() == Status.READY && excluded.guide().status() == Status.STALE
                    && excluded.guide().work() >= blocked.plan().report().work(),
                "exclude with the same grant and stale old guide");
            require(route.exclude(blocked.plan()).status() == Status.STALE,
                "exclude consumes the proof revision");
        }
        long spent = route.report().work();
        require(route.restartRepair(START).status() == Status.PLANNING
                && finish(route).status() == Status.READY,
            "restart the revised guide explicitly");
        var alternative = route.copyPath().path();
        require(route.report().work() > spent && alternative.get(1).equals(preferred.get(1))
                && alternative.getLast().state() == GOAL
                && alternative.getLast().action().orElseThrow() + 1
                    == preferred.getLast().action().orElseThrow(),
            "only the physically exhausted directed action is excluded");
    }

    private static void run(RegionalWorld world, DetailKind kind) {
        RegionalGeometry.Provider provider = (region, bytes, work) -> nativeRegion(region, kind);
        try (var route = openProfiled(world, kind);
            var first = route.refineRepairGeometry(0, FIRST_WINDOW, provider)) {
            require(prepare(first.plan()).status() == Status.READY, "prepare the preceding window");
            var execution = first.plan().admit(EXECUTION);
            var host = new ExecutionDriver(BODY, WORLD, tileState(2 * START + .5, kind));
            var begin = execution.propose(host.current, .25).command().orElseThrow();
            execution.acknowledge(host.apply(begin, null));
            selectParallel(route, provider);
            try (var next = route.refineRepairGeometry(1, NEXT_WINDOW, provider)) {
                require(prepare(next.plan()).status() == Status.READY && next.finalStep(),
                    "prepare the parallel port");
                require(execution.stageRegional(next.plan(), PERMIT, WINDOW_BYTES) == Status.READY,
                    "retain the authority while adopting the parallel port");
            }
            route.close();
            for (int tick = 0; tick < 64 && execution.report().phase() != Phase.COMPLETED; tick++) {
                var command = execution.propose(host.current, .25).command().orElseThrow();
                require(command.execution().equals(EXECUTION),
                    "the repaired guide does not replace the authority");
                execution.acknowledge(
                    host.apply(command, ExecutionDriver.references(execution, command)));
            }
            var report = execution.report();
            require(report.phase() == Phase.COMPLETED && report.authority() == Authority.FREE
                    && report.arrival().orElseThrow().equals(host.current) && report.work() <= WORK
                    && Math.abs(host.current.state().position().x() - (2 * GOAL + .5)) < .001,
                "observe arrival through the parallel port after releasing the repair guide");
        }
    }

    private static RegionalRoute openProfiled(RegionalWorld world, DetailKind kind) {
        var domain = kind == DetailKind.GROUND ? Domain.GROUND : Domain.VOLUME;
        try (var profile = RegionalRouteContract.refinementProfile(2048, domain)) {
            try (var unexpected = open(world, 1, profile, new Revision(71, 1))) {
                throw new AssertionError("Accepted the wrong profile provenance");
            } catch (PlanningException failure) {
                require(failure.report().status() == Status.INVALID && failure.report().work() == 0,
                        "a mismatched profile revision refuses before searching");
            }
            return open(world, 1, profile, RegionalRouteContract.REFINEMENT_PROFILE);
        }
    }

    private static void refusals(RegionalWorld world) {
        RegionalGeometry.Provider provider =
            (region, bytes, work) -> nativeRegion(region, DetailKind.VOLUME);
        try (var route = open(world, 0); var foreign = open(world, 1)) {
            for (var status : List.of(Status.MISSING_DATA, Status.WORK_LIMIT)) {
                expectRefusal(route,
                    (region, bytes, work) -> new RegionalGeometry.Load(status, null, 1), status);
                require(route.report().status() == Status.READY,
                    "non-probative refusal preserves the guide");
            }
            try (var failed = route.refineRepairGeometry(1, NEXT_WINDOW, provider)) {
                require(prepare(failed.plan()).status() == Status.NO_PATH,
                    "complete failed attempt under zero exclusion capacity");
                require(route.exclude(failed.plan()).status() == Status.MEMORY_LIMIT
                        && route.report().status() == Status.READY,
                    "zero exclusion capacity preserves the guide");
                require(foreign.exclude(failed.plan()).status() == Status.INVALID
                        && foreign.report().status() == Status.READY,
                    "a different view cannot adopt this proof");
                var original = route.report().topology();
                require(route.publishRevision(
                            new Revision(original.identity(), original.revision() + 1))
                            == Status.READY
                        && route.exclude(failed.plan()).status() == Status.STALE,
                    "a new topology stales old physical proof");
            }
            require(route.restartRepair(START).status() == Status.PLANNING
                    && finish(route).status() == Status.READY,
                "explicit restart adopts the new topology");
        }
    }

    static void run() {
        MovementValidator validator =
            (body, phase, bounds, work) -> new MovementValidator.Validation(Status.READY, 1);
        try (var world = RegionalWorld.open(WORLD, REST, validator)) {
            run(world, DetailKind.GROUND);
            run(world, DetailKind.VOLUME);
            capturedSearch(world);
            capturedGuide(world);
            refusals(world);
        }
    }
}

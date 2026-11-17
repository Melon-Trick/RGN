// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.List;
import java.util.OptionalDouble;
import java.util.concurrent.atomic.AtomicInteger;
import rgn.RegionalRouteContract.DetailKind;
import rgn.RegionalRouteContract.Host;
import rgn.movement.MovementValidator;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.regional.RegionalGeometry;
import rgn.navigation.regional.RegionalMovementReference;
import rgn.navigation.regional.RegionalRefinement;
import rgn.navigation.regional.RegionalRoute;
import rgn.navigation.regional.RegionalRoute.AnchorLookup;
import rgn.navigation.regional.RegionalRoute.Evaluation;
import rgn.navigation.regional.RegionalRoute.Expansion;
import rgn.navigation.regional.RegionalRoute.Input;
import rgn.navigation.regional.RegionalRoute.Limits;
import rgn.navigation.regional.RegionalRoute.PortLookup;
import rgn.navigation.regional.RegionalWorld;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.RegionalRouteContract.REFINEMENT_PROFILE;
import static rgn.RegionalRouteContract.REST;
import static rgn.RegionalRouteContract.WORLD;
import static rgn.RegionalRouteContract.finish;
import static rgn.RegionalRouteContract.nativeRegion;
import static rgn.RegionalRouteContract.prepare;
import static rgn.RegionalRouteContract.tileState;

final class RegionalCatalogueContract {
    private static final String KEY = "régional";
    private static final long WORK = 1_000_000;
    private static final long WINDOW_BYTES = 1 << 21;
    private static final int GOAL = 2;

    private RegionalCatalogueContract() {}

    record SelectedHost(Host source, RegionalMovementReference reference, double duration)
        implements RegionalRoute.Host {
        SelectedHost(Host source, RegionalMovementReference reference) {
            this(source, reference, 2);
        }

        public Evaluation evaluate(long state, long work) { return source.evaluate(state, work); }
        public Expansion expand(long state, long capacity, long work) {
            return source.expand(state, capacity, work);
        }
        public AnchorLookup anchor(long state, long work) { return source.anchor(state, work); }
        public PortLookup port(long from, long target, long action, long work) {
            return PortLookup.selected(new RegionalRoute.CataloguePort(1, 0, reference, duration),
                                       1);
        }
    }

    private static void require(boolean condition, String message) {
        if (!condition)
            throw new AssertionError(message);
    }

    static NavigationProfile profile(DetailKind kind) {
        var region = nativeRegion(new Revision(100, 1), kind).region();
        var named = switch (region.source()) {
            case RegionalGeometry.Ground ground ->
                new NavigationProfile.NamedMove(KEY, ground.moves().getFirst(),
                                                OptionalDouble.empty());
            case RegionalGeometry.Volume volume ->
                new NavigationProfile.NamedMove(KEY, volume.moves().getFirst().movement(),
                                                OptionalDouble.of(8));
        };
        try (var builder = NavigationProfile.profile(
                 NavigationContextContract.chainSettings(WORK, 65536, 0, 65536))) {
            return builder.movements(List.of(named), List.of(KEY))
                .routing(SearchStrategy.DIJKSTRA)
                .execution(new PreparationSettings(.001, .001, .001, .25))
                .limits(new NavigationProfile.Limits(2048, 2048, WINDOW_BYTES, 4096, 4096, 8, 65536,
                                                     65536, 4096))
                .resolve(new Revision(201, 1));
        }
    }

    static RegionalGeometry.ProfiledProvider
    provider(DetailKind kind, RegionalMovementReference movement, AtomicInteger loads) {
        return (revision, bytes, work) -> {
            loads.incrementAndGet();
            var load = nativeRegion(revision, kind);
            var region = load.region();
            var source = switch (region.source()) {
                case RegionalGeometry.Ground ground -> ground.withMovements(List.of(movement));
                case RegionalGeometry.Volume volume -> volume.withMovements(List.of(movement));
            };
            return new RegionalGeometry.Load(
                load.status(),
                new RegionalGeometry.Region(region.revision(), region.bounds(),
                                            region.translation(), region.rotation(), source),
                load.work());
        };
    }

    private static Input guideInput() {
        var base = RegionalRouteContract.input(SearchStrategy.A_STAR, true, 2);
        var caps = base.limits();
        return new Input(base.topology(), 0, GOAL, base.body(), base.strategy(), base.complete(),
                         new Limits(WORK, caps.maximumStates(), caps.maximumQueuedEntries(),
                                    caps.maximumSearchBytes(), caps.maximumEdgesPerExpansion(),
                                    caps.maximumEdgeBytes(), caps.maximumPathBytes()));
    }

    private static RegionalRefinement.Profiled refinement(NavigationProfile profile, int index,
                                                          long lookup) {
        return new RegionalRefinement.Profiled(
            WORLD, new Revision(50, index + 1), REST, profile,
            new RegionalRefinement.WindowLimits(WORK, lookup, 4096, WINDOW_BYTES));
    }

    private static SelectedHost host(RegionalMovementReference move) { return host(move, 2); }
    private static SelectedHost host(RegionalMovementReference move, double duration) {
        return new SelectedHost(new Host(false, false, 0L, GOAL), move, duration);
    }

    private static void expect(RegionalRoute route, RegionalWorld world,
                               RegionalRefinement.Profiled input,
                               RegionalGeometry.ProfiledProvider provider, Status expected) {
        try (var ignored = route.refineGeometry(0, input, provider, world)) {
            throw new AssertionError("Accepted an unavailable catalogue reference: " + expected);
        } catch (PlanningException failure) {
            require(failure.report().status() == expected,
                    "expected " + expected + " received " + failure.report());
        }
    }

    private static void refusals(RegionalWorld world, NavigationProfile profile,
                                 RegionalMovementReference current) {
        var old = new RegionalMovementReference(KEY, new Revision(current.model().identity(), 2));
        var unknown = new RegionalMovementReference("absent", current.model());
        for (var invalid : List.of(host(old), host(unknown), host(current, 1))) {
            var expected = invalid.reference().equals(old) ? Status.STALE : Status.UNSUPPORTED;
            try (var route = RegionalRoute.open(guideInput(), invalid)) {
                require(finish(route).status() == Status.READY,
                        "metadata remains an abstract guide");
                var loads = new AtomicInteger();
                var input = refinement(profile, 0, 4096);
                require(route.resolve(0, input.window(), 4096).status() == Status.READY,
                        "the declaration remains readable without verification");
                var resolved = route.resolveSelected(0, input.window(), 4096, profile);
                require(resolved.status() == expected && resolved.step().isEmpty(),
                        "selected inspection rejects an invalid port reference");
                long before = resolved.route().work();
                expect(route, world, input, provider(DetailKind.VOLUME, current, loads), expected);
                require(route.report().work() > before,
                        "physical preflight uses the same guide's cumulative credit");
                require(loads.get() == 0, "invalid port must precede all region acquisitions");
            }
        }
        try (var route = RegionalRoute.open(guideInput(), host(current))) {
            require(finish(route).status() == Status.READY, "guide for key limits");
            var loads = new AtomicInteger();
            var input = refinement(profile, 0, 0);
            var refused = route.resolveSelected(0, input.window(), 0, profile);
            require(refused.status() == Status.MEMORY_LIMIT && refused.step().isEmpty(),
                    "bounded inspection refuses before publishing a partial step");
            try (var noSelection = RegionalRouteContract.refinementProfile(2048, Domain.VOLUME)) {
                var before = route.report();
                var missing = route.resolveSelected(0, input.window(), 4096, noSelection);
                require(missing.status() == Status.UNSUPPORTED && missing.route().equals(before),
                        "a profile without a movement table opens no lookup");
            }
            expect(route, world, refinement(profile, 0, 0),
                   provider(DetailKind.VOLUME, current, loads), Status.MEMORY_LIMIT);
            require(loads.get() == 0, "port lookup quota does not load regions");
            expect(route, world, refinement(profile, 0, 4096),
                   provider(DetailKind.VOLUME, old, loads), Status.STALE);
            require(loads.get() == 1,
                    "an invalid first region is never followed by the second load");
        }
    }

    private static void journey(RegionalWorld world, NavigationProfile profile,
                                RegionalMovementReference movement, DetailKind kind,
                                boolean repair) {
        var input = refinement(profile, 0, 4096);
        try (var route = repair ? RegionalRoute.openRepair(
                                      guideInput(), host(movement),
                                      new RegionalRoute.RepairSettings(
                                          new Revision(70, 1), REFINEMENT_PROFILE, input, 2, 4096),
                                      world)
                                : RegionalRoute.open(guideInput(), host(movement))) {
            require(finish(route).status() == Status.READY, "catalogued guide");
            var declared = route.resolve(0, input.window(), 4096);
            require(declared.status() == Status.READY &&
                        declared.step().orElseThrow().port().orElseThrow().model().equals(
                            movement.model()),
                    "the guide reports the expected model revision");
            var selected = route.resolveSelected(0, input.window(), 4096, profile);
            if (repair) {
                require(selected.status() == Status.INVALID && selected.step().isEmpty() &&
                            selected.route().equals(declared.route()),
                        "the repair guide refuses an override of its captured selection");
            } else {
                require(selected.status() == Status.READY &&
                            selected.step().equals(declared.step()) &&
                            selected.route().work() > declared.route().work(),
                        "direct inspection reports the verified step under the guide credit");
            }
            require(world.residentBytes() == 0, "inspecting a port acquires no regional window");
            var loads = new AtomicInteger();
            var provider = provider(kind, movement, loads);
            try (var first = repair ? route.refineRepairGeometry(0, input.window(), provider)
                                    : route.refineGeometry(0, input, provider, world)) {
                require(prepare(first.plan()).status() == Status.READY, "first catalogued window");
                var identity = new Revision(54, 1);
                var execution = first.plan().admit(identity);
                var nextInput = refinement(profile, 1, 4096);
                try (var next = repair ? route.refineRepairGeometry(1, nextInput.window(), provider)
                                       : route.refineGeometry(1, nextInput, provider, world)) {
                    require(prepare(next.plan()).status() == Status.READY &&
                                execution.stageRegional(next.plan(), new Revision(60, 1),
                                                        2 * WINDOW_BYTES) == Status.READY,
                            "another window reuses the selected table under the same authority");
                }
                var host = new ExecutionDriver(guideInput().body(), WORLD, tileState(.5, kind));
                for (int tick = 0; tick < 64 && execution.report().phase() != Phase.COMPLETED;
                     ++tick) {
                    var command = execution.propose(host.current, .25).command().orElseThrow();
                    require(command.execution().equals(identity), "authority follows both windows");
                    execution.acknowledge(
                        host.apply(command, ExecutionDriver.references(execution, command)));
                }
                var report = execution.report();
                require(loads.get() == 4 && report.phase() == Phase.COMPLETED &&
                            report.authority() == Authority.FREE &&
                            report.arrival().orElseThrow().equals(host.current) &&
                            Math.abs(host.current.state().position().x() - 4.5) < .001,
                        "both windows end in one observed arrival");
            }
        }
    }

    static void run() {
        try (var world =
                 RegionalWorld.open(WORLD, REST,
                                    (body, phase, bounds,
                                     work) -> new MovementValidator.Validation(Status.READY, 1))) {
            for (var kind : List.of(DetailKind.GROUND, DetailKind.VOLUME)) {
                var reference = new RegionalMovementReference(
                    KEY, new Revision(kind == DetailKind.GROUND ? 80 : 81, 1));
                try (var profile = profile(kind)) {
                    journey(world, profile, reference, kind, false);
                    journey(world, profile, reference, kind, true);
                    if (kind == DetailKind.VOLUME)
                        refusals(world, profile, reference);
                }
            }
        }
    }
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.List;
import java.util.Optional;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.RegionalRouteContract.DetailKind;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.regional.NativeRegionalRouteQuery;
import rgn.internal.jni.navigation.regional.NativeRegionalWorld;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.MovementStatus;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.regional.RegionalGeometry;
import rgn.navigation.regional.RegionalRefinement;
import rgn.navigation.regional.RegionalRoute;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;
import rgn.support.Status;

final class JniRegionalRepairContract {
    private static final long BYTES = 1 << 20, WORK = 1000000;
    private static final Revision TOPOLOGY = new Revision(2300, 1), WINDOW = new Revision(2301, 1);
    private static final NativeRegionalWorld.Limits LIMITS = new NativeRegionalWorld.Limits(
        new NativePlan.Limits(WORK, BYTES, BYTES), BYTES, BYTES, BYTES);
    private static final RegionalGeometry.Provider VOLUME =
        (revision, bytes, work) -> RegionalRouteContract.nativeRegion(revision, DetailKind.VOLUME);

    private JniRegionalRepairContract() {}

    private static final class Host implements RegionalRoute.Host {
        private final RegionalRouteContract.Host guide = new RegionalRouteContract.Host(false, false, 0, 2);
        public RegionalRoute.Evaluation evaluate(long state, long work) { return guide.evaluate(state, work); }
        public RegionalRoute.Expansion expand(long state, long capacity, long work) {
            return guide.expand(state, capacity, work);
        }
        public RegionalRoute.AnchorLookup anchor(long state, long work) { return guide.anchor(state, work); }
        public RegionalRoute.PortLookup port(long from, long target, long action, long work) {
            long preferred = RegionalRouteContract.FIRST_ACTION + 2 * from + 1;
            require(target == from + 1 && (action == preferred || action == preferred - 1),
                    "directed port identity");
            double range = from == 1 && action == preferred ? .125 : 4;
            var model = new CubicMovement(new Revision(action, 1), 2, 4, range, 2, 0, 2, 0, 0, 0,
                MovementMetric.SPATIAL, Contact.ENDPOINT_SUPPORT, EndpointSupport.ANY);
            return new RegionalRoute.PortLookup(Status.READY, Optional.of(new RegionalRoute.Port(1, 0, model)), 1);
        }
    }

    private static void require(boolean condition, String detail) {
        if (!condition)
            throw new AssertionError(detail);
    }
    private static NativeRegionalRouteQuery.Build open(JniRegionalPlanContract.Fixture f, int revision,
        long exclusions, long exclusionBytes, NativeRegionalWorld.Limits limits, boolean complete) {
        var input = new RegionalRoute.Input(
            TOPOLOGY, 0, 2, JniRegionalPlanContract.BODY, SearchStrategy.DIJKSTRA, complete,
            new RegionalRoute.Limits(limits.plan().work(), 32, 64, BYTES, 2, 128, BYTES));
        return NativeRegionalRouteQuery.openRepair(input, new Host(), new NativeRegionalRouteQuery.RepairSettings(
            new Revision(revision, 1), f.profile, f.world, limits, BYTES, BYTES, exclusions, exclusionBytes));
    }
    private static void found(NativeRegionalRouteQuery route) {
        var report = route.advance(32);
        require(report.search().status() == SearchQuery.Phase.FOUND, "guide must be found " + report);
    }
    private static NativePlan plan(NativeRegionalWorld.RouteBuild result) {
        var opened = result.preparation().orElseThrow(() -> new AssertionError("window lookup " + result));
        return opened.plan().orElseThrow(() -> new AssertionError("window preparation " + opened.report()));
    }
    private static void settle(NativePlan plan, Status expected) {
        var report = plan.report();
        for (int i = 0; i < 32 && report.status() == Status.PLANNING; ++i)
            report = plan.advance(128);
        require(report.status() == expected, "physical plan " + report);
    }
    private static void requirePinned(NativeRegionalRouteQuery route) {
        try {
            route.close();
            throw new AssertionError("route closed with live physical evidence");
        } catch (IllegalStateException expected) {
            require(route.report().work() > 0, "refused close preserves the route handle");
        }
    }

    private static void arrival() {
        try (var f = new JniRegionalPlanContract.Fixture();
             var route = open(f, 2302, 1, 24, LIMITS, true).query().orElseThrow();
             var foreign = open(f, 2303, 1, 24, LIMITS, true).query().orElseThrow()) {
            found(route);
            found(foreign);
            f.profile.close();
            var preferred = route.copyPage(0, 8, BYTES).steps();
            var before = route.report().work();
            try (var first = plan(f.world.refineRepairGeometry(route, 0, WINDOW, VOLUME))) {
                settle(first, Status.READY);
                require(first.report().work() == route.report().work() && first.report().work() > before,
                        "guide and physical plan debit the exact same grant");
                var driver = new ExecutionDriver(JniRegionalPlanContract.BODY, f.host.revision,
                                                 first.sequence().orElseThrow().initial());
                require(first.admit(new Revision(2304, 1)).committed(), "admit the first window");
                JniExecutionContract.begin(first, driver);
                var nextWindow = new Revision(WINDOW.identity(), 2);
                try (var failed = plan(f.world.refineRepairGeometry(route, 1, nextWindow, VOLUME))) {
                    if (failed.report().status() == Status.PLANNING) {
                        require(failed.regionalResidentBytes() > 0, "planning owns its region lease");
                        require(route.exclude(failed).status() == Status.INVALID, "unfinished proof");
                    }
                    settle(failed, Status.NO_PATH);
                    requirePinned(route);
                    var duplicate = f.world.refineRepairGeometry(route, 1, nextWindow, VOLUME);
                    require(duplicate.lookupStatus() == Status.AUTHORITY_UNRESOLVED,
                            "one physical attempt may own the repair view");
                    require(foreign.exclude(failed).status() == Status.INVALID, "another view cannot submit the proof");
                    var exclusion = route.exclude(failed);
                    require(exclusion.status() == Status.READY && exclusion.guide().search().status() == SearchQuery.Phase.STALE &&
                                exclusion.guide().work() == failed.report().work(),
                            "no-path proof excludes under the same grant and stales the guide");
                    require(route.exclude(failed).status() == Status.STALE, "a proof revision is single-use");
                }
                var spent = route.report().work();
                require(route.restartRepair(0).status() == Status.PLANNING, "explicit repair restart");
                found(route);
                var alternative = route.copyPage(0, 8, BYTES).steps();
                require(route.report().work() > spent && alternative.get(1).equals(preferred.get(1)) &&
                            alternative.getLast().action().orElseThrow() + 1 == preferred.getLast().action().orElseThrow(),
                        "restart excludes only the exact physical arc");
                try (var next = plan(f.world.refineRepairGeometry(route, 1, nextWindow, VOLUME))) {
                    settle(next, Status.READY);
                    require(first.stageRegional(next, new Revision(2305, 1), BYTES) == MovementStatus.READY,
                            "stage the alternative under the live authority");
                }
                var workAtClose = route.report().work();
                route.close();
                var arrival = JniExecutionContract.finish(first, driver);
                require(arrival.phase() == Phase.COMPLETED && Math.abs(driver.current.state().position().x() - 4.5) < .001 &&
                            first.report().work() >= workAtClose && first.report().work() <= WORK,
                        "close the guide and reach the original destination on the same grant");
            }
        }
    }

    private static void refusalsAndRefresh() {
        try (var f = new JniRegionalPlanContract.Fixture();
             var route = open(f, 2306, 0, 0, LIMITS, false).query().orElseThrow()) {
            require(open(f, 2307, 1, 23, LIMITS, true).status() == Status.MEMORY_LIMIT,
                    "exclusion cap refuses before allocation");
            var predebited = new NativeRegionalWorld.Limits(
                new NativePlan.Limits(WORK, BYTES, BYTES, 1), BYTES, BYTES, BYTES);
            require(open(f, 2308, 1, 24, predebited, true).status() == Status.INVALID,
                    "repair setup cannot install a different preparation grant");
            long provider = NativeRegionalWorld.providerBytes();
            var insufficient = new NativeRegionalWorld.Limits(
                new NativePlan.Limits(WORK, BYTES, BYTES), BYTES, provider - 1, BYTES);
            var noControl = open(f, 2310, 1, 24, insufficient, true);
            require(noControl.status() == Status.MEMORY_LIMIT && noControl.work() == 0 &&
                        noControl.query().isEmpty(),
                    "provider control one byte short refuses before work");
            var exact = new NativeRegionalWorld.Limits(new NativePlan.Limits(WORK, BYTES, BYTES),
                                                       BYTES, provider, BYTES);
            try (var admitted = open(f, 2311, 1, 24, exact, true).query().orElseThrow()) {
                require(admitted.report().work() == 0, "exact provider control fits");
            }
            found(route);
            var missing = f.world.refineRepair(route, 1, WINDOW,
                (revision, bytes, work) -> new RegionalRefinement.Load(Status.MISSING_DATA, null, 1));
            require(missing.preparation().orElseThrow().report().status() == Status.MISSING_DATA &&
                        missing.preparation().orElseThrow().plan().isEmpty(),
                    "missing detail publishes no proof owner");
            try (var partial = plan(f.world.refineRepair(route, 1, WINDOW, (revision, bytes, work) -> {
                     double x = 2 * (revision.identity() - 100);
                     var bounds = new Bounds(new Vec3(x, -1, -1), new Vec3(x + 2, 1, 1));
                     var nodes = List.of(new RegionalRefinement.Node(JniMovementSourceContract.state(x), 0, 0),
                                         new RegionalRefinement.Node(JniMovementSourceContract.state(x + 1), 0, 0));
                     return new RegionalRefinement.Load(Status.READY, new RegionalRefinement.Region(
                         revision, bounds, nodes, List.of(), false), 1);
                 }))) {
                settle(partial, Status.MISSING_DATA);
                require(route.exclude(partial).status() == Status.INVALID &&
                            route.report().search().status() == SearchQuery.Phase.FOUND,
                        "partial native search supplies no proof even with a retained owner");
            }
            try (var failed = plan(f.world.refineRepairGeometry(route, 1, WINDOW, VOLUME))) {
                settle(failed, Status.NO_PATH);
                require(route.exclude(failed).status() == Status.MEMORY_LIMIT &&
                            route.report().search().status() == SearchQuery.Phase.FOUND,
                        "exclusion cap refusal leaves a usable guide");
                var revision = new Revision(TOPOLOGY.identity(), 2);
                var work = route.report().work();
                require(route.publishRevision(revision) == Status.READY &&
                            route.report().search().status() == SearchQuery.Phase.STALE,
                        "new topology invalidates the current query");
                require(route.restartRepair(0).status() == Status.PLANNING &&
                            route.report().topology().equals(revision) && route.report().work() > work &&
                            route.exclude(failed).status() == Status.STALE,
                        "refresh cannot renew work or reuse old physical evidence");
            }
            found(route);
        }
    }

    private static void exhaustedGrant() {
        long maximum = 128;
        var limits = new NativeRegionalWorld.Limits(new NativePlan.Limits(maximum, BYTES, BYTES),
                                                   BYTES, BYTES, BYTES);
        try (var f = new JniRegionalPlanContract.Fixture();
             var route = open(f, 2309, 1, 24, limits, true).query().orElseThrow()) {
            found(route);
            require(route.copyPage(0, 1, BYTES).status() == Status.READY, "materialize the bounded path");
            long remaining = maximum - route.report().work();
            require(remaining > 0, "the fixture must leave some page credits");
            for (long index = 0; index < remaining; ++index)
                require(route.copyPage(0, 1, BYTES).status() == Status.READY, "one credit per cached step");
            var refused =
                f.world.refineRepairGeometry(route, 0, WINDOW, (revision, bytes, work) -> {
                    throw new AssertionError("an exhausted guide attempted physical loading");
                });
            require(refused.preparation()
                                .map(value -> value.report().status())
                                .orElse(refused.lookupStatus()) == Status.WORK_LIMIT &&
                        route.report().work() == maximum,
                    "physical refinement never renews the exhausted shared grant");
            require(route.report().work() == maximum &&
                        route.publishRevision(new Revision(TOPOLOGY.identity(), 2)) == Status.READY,
                    "publish a newer topology without buying credits");
            var restart = route.restartRepair(0);
            require(restart.status() == Status.WORK_LIMIT && restart.guide().work() == maximum &&
                        restart.guide().search().status() == SearchQuery.Phase.STALE,
                    "refresh cannot renew an exhausted grant");
        }
    }

    private static void worldOwnership() {
        try (var f = new JniRegionalPlanContract.Fixture(BYTES, true)) {
            try (var route = open(f, 2310, 1, 24, LIMITS, true).query().orElseThrow()) {
                JniRegionalPlanContract.requireRetainedWorld(f.world);
                found(route);
                try (var first = plan(f.world.refineRepairGeometry(route, 0, WINDOW, VOLUME))) {
                    settle(first, Status.READY);
                    JniRegionalPlanContract.requireRetainedWorld(f.world);
                }
                JniRegionalPlanContract.requireRetainedWorld(f.world);
            }
            require(f.world.residentBytes() == 0, "retiring the repair route releases the world");
            f.world.close();
        }
    }

    static void run() {
        arrival();
        refusalsAndRefresh();
        exhaustedGrant();
        worldOwnership();
    }
}

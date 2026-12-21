// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.List;
import java.util.Optional;
import java.util.function.Supplier;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.RegionalRouteContract.DetailKind;
import rgn.internal.jni.navigation.plan.BoundPlan;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.MovementStatus;
import rgn.navigation.NavigationFrame;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.regional.RegionalGeometry;
import rgn.navigation.regional.RegionalRefinement;
import rgn.navigation.regional.RegionalRoute;
import rgn.navigation.regional.RegionalRoute.RepairLimits;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;
import rgn.support.Status;

final class JniRegionalRepairContract {
    private static final long BYTES = 1 << 20, WORK = 1000000;
    private static final Revision TOPOLOGY = new Revision(2300, 1), WINDOW = new Revision(2301, 1);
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
    private static RegionalRoute open(JniRegionalPlanContract.Fixture f, int revision,
                                      long exclusions, long exclusionBytes, long work,
                                      boolean complete) {
        return open(f, revision, exclusions, exclusionBytes, work, work, complete,
                    new RepairLimits(BYTES, BYTES, BYTES, BYTES));
    }
    private static RegionalRoute open(JniRegionalPlanContract.Fixture f, int revision,
                                      long exclusions, long exclusionBytes, long work,
                                      long physicalWork, boolean complete, RepairLimits caps) {
        var input = new RegionalRoute.Input(
            TOPOLOGY, 0, 2, JniRegionalPlanContract.BODY, SearchStrategy.DIJKSTRA, complete,
            new RegionalRoute.Limits(work, 32, 64, BYTES, 2, 128, BYTES));
        try (var profile = f.selectedProfile()) {
            var physical = new RegionalRefinement.Profiled(
                f.host.revision, WINDOW, RegionalRouteContract.REST, profile,
                new RegionalRefinement.WindowLimits(physicalWork, BYTES, BYTES, BYTES));
            var settings = RegionalRoute.RepairSettings.forProfile(
                new Revision(revision, 1), physical, exclusions, exclusionBytes, caps);
            return RegionalRoute.openRepair(input, new Host(), settings, f.world);
        }
    }
    private static void found(RegionalRoute route) {
        var report = route.advance(32);
        require(report.status() == Status.READY, "guide must be found " + report);
    }
    private static void settle(NavigationPlan plan, Status expected) {
        var report = plan.report();
        if (report.status() == Status.PLANNING) {
            var paused = plan.advanceFrame(new NavigationFrame.Limits(128, 0));
            require(paused.frame().stop() == NavigationFrame.Stop.TIME_LIMIT &&
                        paused.frame().steps() == 0 && paused.report().status() == Status.PLANNING,
                    "pausing keeps the selection and window live");
            var previous = paused.frame();
            for (int i = 0; i < 32 && report.status() == Status.PLANNING; ++i) {
                var result = plan.advanceFrame(new NavigationFrame.Limits(128, Long.MAX_VALUE));
                var frame = result.frame();
                report = result.report();
                require(frame.workLimit() == previous.workLimit() &&
                            frame.workUsed() >= previous.workUsed() &&
                            frame.stop() == (report.status() == Status.PLANNING
                                                 ? NavigationFrame.Stop.STEP_LIMIT
                                                 : NavigationFrame.Stop.SETTLED),
                        "regional preparation preserves the grant and reports settlement");
                previous = frame;
            }
        }
        require(report.status() == expected, "physical plan " + report);
    }
    private static void requirePinned(RegionalRoute route) {
        try {
            route.close();
            throw new AssertionError("route closed with live physical evidence");
        } catch (IllegalStateException expected) {
            require(route.report().work() > 0, "refused close preserves the route handle");
        }
    }
    private static PlanningException refusal(Status expected,
                                             Supplier<? extends AutoCloseable> open) {
        try (var unexpected = open.get()) {
            throw new AssertionError("Expected " + expected);
        } catch (PlanningException failure) {
            require(failure.report().status() == expected, "repair refusal " + failure.report());
            return failure;
        } catch (Exception failure) {
            throw new AssertionError(failure);
        }
    }

    private static void arrival() {
        try (var f = new JniRegionalPlanContract.Fixture();
             var route = open(f, 2302, 1, 24, WORK, true);
             var foreign = open(f, 2303, 1, 24, WORK, true)) {
            found(route);
            found(foreign);
            f.profile.close();
            var preferred = route.copyPathPage(0, 8, BYTES).path();
            var before = route.report().work();
            try (var firstWindow = route.refineRepairGeometry(0, WINDOW, VOLUME)) {
                settle(firstWindow.plan(), Status.READY);
                var first = BoundPlan.nativeValue(firstWindow.plan());
                require(first.report().work() == route.report().work() && first.report().work() > before,
                        "guide and physical plan debit the exact same grant");
                var driver = new ExecutionDriver(JniRegionalPlanContract.BODY, f.host.revision,
                                                 first.sequence().orElseThrow().initial());
                require(first.admit(new Revision(2304, 1)).committed(), "admit the first window");
                JniExecutionContract.begin(first, driver);
                var nextWindow = new Revision(WINDOW.identity(), 2);
                try (var rejected = route.refineRepairGeometry(1, nextWindow, VOLUME)) {
                    var failed = rejected.plan();
                    if (failed.report().status() == Status.PLANNING) {
                        require(rejected.detailResidentBytes() > 0,
                                "planning owns its region lease");
                        require(route.exclude(failed).status() == Status.INVALID, "unfinished proof");
                    }
                    settle(failed, Status.NO_PATH);
                    requirePinned(route);
                    refusal(Status.AUTHORITY_UNRESOLVED,
                            () -> route.refineRepairGeometry(1, nextWindow, VOLUME));
                    require(foreign.exclude(failed).status() == Status.INVALID, "another view cannot submit the proof");
                    var exclusion = route.exclude(failed);
                    require(exclusion.status() == Status.READY &&
                                exclusion.guide().status() == Status.STALE &&
                                exclusion.guide().work() == failed.report().work(),
                            "no-path proof excludes under the same grant and stales the guide");
                    require(route.exclude(failed).status() == Status.STALE, "a proof revision is single-use");
                }
                var spent = route.report().work();
                require(route.restartRepair(0).status() == Status.PLANNING, "explicit repair restart");
                found(route);
                var alternative = route.copyPathPage(0, 8, BYTES).path();
                require(route.report().work() > spent && alternative.get(1).equals(preferred.get(1)) &&
                            alternative.getLast().action().orElseThrow() + 1 == preferred.getLast().action().orElseThrow(),
                        "restart excludes only the exact physical arc");
                try (var next = route.refineRepairGeometry(1, nextWindow, VOLUME)) {
                    settle(next.plan(), Status.READY);
                    require(first.stageRegional(BoundPlan.nativeValue(next.plan()),
                                                new Revision(2305, 1),
                                                BYTES) == MovementStatus.READY,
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
             var route = open(f, 2306, 0, 0, WORK, false)) {
            checkControls(f);
            found(route);
            var absent = refusal(Status.MISSING_DATA,
                    ()
                        -> route.refineRepair(
                            1, WINDOW,
                            (revision, bytes,
                             work) -> new RegionalRefinement.Load(Status.MISSING_DATA, null, 1)));
            require(absent.missingRegion().orElseThrow().equals(new Revision(101, 1)),
                    "the repair opening projects the first unavailable region revision");
            try (var detail = route.refineRepair(1, WINDOW, (revision, bytes, work) -> {
                double x = 2 * (revision.identity() - 100);
                var bounds = new Bounds(new Vec3(x, -1, -1), new Vec3(x + 2, 1, 1));
                var nodes = List.of(
                    new RegionalRefinement.Node(JniMovementSourceContract.state(x), 0, 0),
                    new RegionalRefinement.Node(JniMovementSourceContract.state(x + 1), 0, 0));
                return new RegionalRefinement.Load(
                    Status.READY,
                    new RegionalRefinement.Region(revision, bounds, nodes, List.of(), false), 1);
            })) {
                var partial = detail.plan();
                settle(partial, Status.MISSING_DATA);
                require(route.exclude(partial).status() == Status.INVALID &&
                            route.report().status() == Status.READY,
                        "partial native search supplies no proof even with a retained owner");
            }
            try (var rejected = route.refineRepairGeometry(1, WINDOW, VOLUME)) {
                var failed = rejected.plan();
                settle(failed, Status.NO_PATH);
                require(route.exclude(failed).status() == Status.MEMORY_LIMIT &&
                            route.report().status() == Status.READY,
                        "exclusion cap refusal leaves a usable guide");
                var revision = new Revision(TOPOLOGY.identity(), 2);
                var work = route.report().work();
                require(route.publishRevision(revision) == Status.READY &&
                            route.report().status() == Status.STALE,
                        "new topology invalidates the current query");
                require(route.restartRepair(0).status() == Status.PLANNING &&
                            route.report().topology().equals(revision) && route.report().work() > work &&
                            route.exclude(failed).status() == Status.STALE,
                        "refresh cannot renew work or reuse old physical evidence");
            }
            found(route);
        }
    }

    private static void checkControls(JniRegionalPlanContract.Fixture fixture) {
        var controls = RegionalRoute.repairControls();
        long plan = controls.planControlBytes(), provider = controls.providerControlBytes();
        long callback = controls.callbackDescriptorBytes();
        var exact = new RepairLimits(BYTES, plan, provider, callback);
        fixture.host.metadataCallback = () -> {
            throw new AssertionError("Invalid repair setup must not read the world");
        };
        refusal(Status.MEMORY_LIMIT, () -> open(fixture, 2307, 1, 23, WORK, true));
        refusal(Status.INVALID, () -> open(fixture, 2308, 1, 24, WORK, WORK - 1, true, exact));
        for (var caps : List.of(new RepairLimits(BYTES, plan - 1, provider, callback),
                                new RepairLimits(BYTES, plan, provider - 1, callback))) {
            var refused = refusal(Status.MEMORY_LIMIT,
                                  () -> open(fixture, 2310, 1, 24, WORK, WORK, true, caps));
            require(refused.report().work() == 0, "short controls refuse before spending work");
        }
        fixture.host.metadataCallback = null;
        try (var admitted = open(fixture, 2311, 1, 24, WORK, WORK, true, exact)) {
            require(admitted.report().work() == 0, "exact controls fit");
            found(admitted);
            try (var window = admitted.refineRepairGeometry(0, WINDOW, VOLUME)) {
                settle(window.plan(), Status.READY);
            }
        }
        var shortCallback = new RepairLimits(BYTES, plan, provider, callback - 1);
        try (var guide = open(fixture, 2312, 1, 24, WORK, WORK, true, shortCallback)) {
            found(guide);
            refusal(Status.MEMORY_LIMIT,
                    () -> guide.refineRepairGeometry(0, WINDOW, (revision, bytes, work) -> {
                        throw new AssertionError("Short callback descriptor reached the loader");
                    }));
        }
        var noPayload = new RepairLimits(0, plan, provider, callback);
        try (var guide = open(fixture, 2313, 1, 24, WORK, WORK, true, noPayload)) {
            found(guide);
            refusal(Status.MEMORY_LIMIT, () -> guide.refineRepairGeometry(0, WINDOW, VOLUME));
            require(fixture.world.residentBytes() == 0,
                    "short plan payload releases the world quota");
        }
    }

    private static void exhaustedGrant() {
        long maximum = 128;
        try (var f = new JniRegionalPlanContract.Fixture();
             var route = open(f, 2309, 1, 24, maximum, true)) {
            found(route);
            require(route.copyPathPage(0, 1, BYTES).status() == Status.READY,
                    "materialize the bounded path");
            long remaining = maximum - route.report().work();
            require(remaining > 0, "the fixture must leave some page credits");
            for (long index = 0; index < remaining; ++index)
                require(route.copyPathPage(0, 1, BYTES).status() == Status.READY,
                        "one credit per cached step");
            refusal(Status.WORK_LIMIT,
                    () -> route.refineRepairGeometry(0, WINDOW, (revision, bytes, work) -> {
                        throw new AssertionError("an exhausted guide attempted physical loading");
                    }));
            require(route.report().work() == maximum,
                    "physical refinement never renews the exhausted shared grant");
            require(route.report().work() == maximum &&
                        route.publishRevision(new Revision(TOPOLOGY.identity(), 2)) == Status.READY,
                    "publish a newer topology without buying credits");
            var refresh = route.refreshRepair();
            require(refresh.status() == Status.WORK_LIMIT && refresh.guide().work() == maximum &&
                        refresh.guide().status() == Status.STALE,
                    "separate refresh cannot renew an exhausted grant");
            var restart = route.restartRepair(0);
            require(restart.status() == Status.WORK_LIMIT && restart.guide().work() == maximum &&
                        restart.guide().status() == Status.STALE,
                    "refresh cannot renew an exhausted grant");
        }
    }

    private static void refreshClearsExclusions() {
        try (var f = new JniRegionalPlanContract.Fixture();
             var route = open(f, 2314, 1, 24, WORK, true)) {
            found(route);
            var preferred = route.copyPathPage(0, 8, BYTES).path();
            try (var rejected = route.refineRepairGeometry(1, WINDOW, VOLUME)) {
                settle(rejected.plan(), Status.NO_PATH);
                require(route.exclude(rejected.plan()).status() == Status.READY,
                        "install a physical exclusion before refreshing");
            }
            require(route.restartRepair(0).status() == Status.PLANNING,
                    "restart with the exclusion");
            found(route);
            require(!route.copyPathPage(0, 8, BYTES).path().equals(preferred),
                    "exclusion changes the guide");

            var revision = new Revision(TOPOLOGY.identity(), 2);
            require(route.publishRevision(revision) == Status.READY,
                    "publish the replacement topology");
            var before = route.report();
            var refresh = route.refreshRepair();
            require(refresh.status() == Status.READY && refresh.guide().status() == Status.STALE &&
                        refresh.guide().work() == before.work() + 1 &&
                        refresh.guide().sourceCalls() == before.sourceCalls() &&
                        refresh.guide().expansions() == before.expansions(),
                    "adopt with one credit and no guide search");
            require(route.copyPathPage(0, 8, BYTES).status() == Status.STALE,
                    "old guide remains stale");
            var repeated = route.refreshRepair();
            require(repeated.status() == Status.STALE &&
                        repeated.guide().work() == refresh.guide().work(),
                    "a repeated refresh spends no credit");

            require(route.restartRepair(0).status() == Status.PLANNING &&
                        route.report().topology().equals(revision),
                    "restart explicitly with the adopted topology");
            found(route);
            require(route.copyPathPage(0, 8, BYTES).path().equals(preferred),
                    "old exclusions were cleared");
        }
    }

    private static void worldOwnership() {
        try (var f = new JniRegionalPlanContract.Fixture(BYTES, true)) {
            try (var route = open(f, 2310, 1, 24, WORK, true)) {
                JniRegionalPlanContract.requireRetainedWorld(f.world);
                found(route);
                try (var first = route.refineRepairGeometry(0, WINDOW, VOLUME)) {
                    settle(first.plan(), Status.READY);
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
        refreshClearsExclusions();
        worldOwnership();
    }
}

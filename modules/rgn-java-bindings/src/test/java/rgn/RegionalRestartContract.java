// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.Optional;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;
import rgn.RegionalRouteContract.DetailKind;
import rgn.RegionalRouteContract.Host;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.MovementValidator;
import rgn.movement.Observation;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.regional.RegionalGeometry;
import rgn.navigation.regional.RegionalRefinement.Departure;
import rgn.navigation.regional.RegionalRefinement;
import rgn.navigation.regional.RegionalRoute.Input;
import rgn.navigation.regional.RegionalRoute;
import rgn.navigation.regional.RegionalWorld;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.RegionalRouteContract.REGIONS;
import static rgn.RegionalRouteContract.REST;
import static rgn.RegionalRouteContract.WORLD;
import static rgn.RegionalRouteContract.finish;
import static rgn.RegionalRouteContract.geometryInput;
import static rgn.RegionalRouteContract.nativeRegion;
import static rgn.RegionalRouteContract.prepare;
import static rgn.RegionalRouteContract.tileState;

final class RegionalRestartContract {
    private static final int START = REGIONS - 2;
    private static final int GOAL = REGIONS - 1;
    private static final long BODY = 4;
    private static final long LOAD_BYTES = 1 << 21;
    private static final Revision OLD_EXECUTION = new Revision(54, 1);
    private static final Revision NEW_EXECUTION = new Revision(55, 1);
    private static final Revision CONNECTOR = new Revision(82, 1);

    private RegionalRestartContract() {}

    private static void require(boolean condition, String detail) {
        if (!condition) {
            throw new AssertionError(detail);
        }
    }

    private static RegionalRoute guide(Path library, long goal, long body, long revision)
        throws Exception {
        var common = RegionalRouteContract.input(SearchStrategy.DIJKSTRA, true, 2);
        var input = new Input(new Revision(common.topology().identity(), revision), START, goal,
            body, common.strategy(), common.complete(), common.limits());
        var route = RegionalRoute.open(library, input, new Host(false, false, 0L, goal));
        var result = finish(route);
        if (result.status() != Status.READY) {
            route.close();
            throw new AssertionError(
                "guide for departure did not reach its abstract goal: " + result.status());
        }
        return route;
    }

    private static void expectRefusal(RegionalRoute route, RegionalRefinement input,
        RegionalGeometry.Provider provider, RegionalWorld world, Departure departure,
        Status expected) {
        try (var unexpected = route.refineGeometryFromStop(input, provider, world, departure)) {
            throw new AssertionError("expected " + expected + " for stopped departure");
        } catch (PlanningException refusal) {
            require(refusal.report().status() == expected,
                "stopped departure expected " + expected + " but got " + refusal.report());
        }
    }

    private static void driveToArrival(MovementExecution execution, ExecutionDriver driver) {
        for (int tick = 0; tick < 32 && execution.report().phase() != Phase.COMPLETED; tick++) {
            var command = execution.propose(driver.current, .25).command().orElseThrow();
            require(command.execution().equals(NEW_EXECUTION),
                "the new plan owns every published effect");
            execution.acknowledge(
                driver.apply(command, ExecutionDriver.references(execution, command)));
        }
        var report = execution.report();
        require(report.phase() == Phase.COMPLETED && report.authority() == Authority.FREE
                && report.arrival().orElseThrow().equals(driver.current)
                && Math.abs(driver.current.state().position().x() - (2 * GOAL + .5)) < .001,
            "a newly admitted authority reaches the original destination with an observed receipt");
    }

    private static void run(Path library, DetailKind kind, boolean moved) throws Exception {
        var loads = new AtomicInteger();
        RegionalGeometry.Provider provider = (region, bytes, work) -> {
            loads.incrementAndGet();
            return nativeRegion(region, kind);
        };
        var rejectConnector = new AtomicBoolean();
        MovementValidator validator = (body, phase, bounds, work) -> {
            require(body == BODY, "physical validator receives the original body");
            return new MovementValidator.Validation(
                rejectConnector.get() && phase.model().equals(CONNECTOR) ? Status.COLLISION
                                                                         : Status.READY,
                1);
        };
        var originalInput = geometryInput(new Revision(50, 1), LOAD_BYTES);
        try (var originalWorld = RegionalWorld.open(library, WORLD, REST, validator);
            var originalGuide = guide(library, GOAL, BODY, 1);
            var original =
                originalGuide.refineGeometry(0, originalInput, provider, originalWorld)) {
            require(
                prepare(original.plan()).status() == Status.READY, "original regional plan ready");
            originalGuide.close();
            var execution = original.plan().admit(OLD_EXECUTION);
            var driver = new ExecutionDriver(BODY, WORLD, tileState(2 * START + .5, kind));
            var begin = execution.propose(driver.current, .25).command().orElseThrow();
            execution.acknowledge(driver.apply(begin, null));
            if (moved) {
                var advance = execution.propose(driver.current, .25).command().orElseThrow();
                execution.acknowledge(
                    driver.apply(advance, ExecutionDriver.references(execution, advance)));
            }
            execution.requestInterruption();
            var stop = execution.propose(driver.current, .25).command().orElseThrow();
            var uncertain = execution.acknowledge(new Receipt(stop.execution(), stop.sequence(),
                Disposition.UNKNOWN, Issue.NONE, Status.READY, Optional.empty()));
            require(stop.kind() == CommandKind.INTERRUPT && execution.regionalStop().isEmpty(),
                "an issued stop does not provide a receipt");
            require(uncertain.phase() == Phase.AWAITING_RECEIPT
                    && uncertain.issue() == Issue.OUTCOME_UNKNOWN,
                "an unknown receipt keeps the previous authority unresolved");
            try (var nextGuide = guide(library, GOAL, BODY, 2)) {
                var unconfirmed = new Departure(execution, driver.current, Optional.empty());
                int before = loads.get();
                expectRefusal(nextGuide, originalInput, provider, originalWorld, unconfirmed,
                    Status.AUTHORITY_UNRESOLVED);
                require(loads.get() == before, "unconfirmed stop never loads detail");
                execution.acknowledge(driver.apply(stop, null));
                var proof = execution.regionalStop().orElseThrow();
                require(proof.observation().equals(driver.current) && proof.destination() == GOAL
                        && proof.topologyIdentity() == nextGuide.report().topology().identity()
                        && execution.regionalResidentBytes() == 0,
                    "confirmed stop retains only the original destination and observation");
                var connector = moved
                    ? Optional.of(new CubicMovement(CONNECTOR, 2, 4, 4, 2, 0, 2, 1, 0, 0,
                          MovementMetric.SPATIAL, Contact.ENDPOINT_SUPPORT, EndpointSupport.ANY))
                    : Optional.<CubicMovement>empty();
                if (moved) {
                    driver.revise();
                }
                var input = new RegionalRefinement(driver.current.source(), new Revision(50, 2),
                    REST, originalInput.settings(), originalInput.limits());
                var departure = new Departure(execution, driver.current, connector);
                try (var world = RegionalWorld.open(library, input.world(), REST, validator)) {
                    verifyRefusals(library, nextGuide, world, input, provider, loads, departure,
                        proof.observation(), rejectConnector, moved);
                    try (var profile = RegionalRouteContract.refinementProfile(2048, false);
                         var next = nextGuide.refineGeometryFromStop(
                             new RegionalRefinement.Profiled(input.world(), input.window(), input.gravity(),
                                                             profile, input.windowLimits()),
                             provider, world, departure)) {
                        profile.close();
                        require(prepare(next.plan()).status() == Status.READY && next.finalStep(),
                            "prepare the resumed final window");
                        var first = next.plan().phase(0).orElseThrow();
                        require(first.initial().equals(driver.current.state())
                                && first.model().equals(CONNECTOR) == moved,
                            "canonical start or checked connector starts at the observed stop");
                        try {
                            next.plan().admit(new Revision(
                                OLD_EXECUTION.identity(), OLD_EXECUTION.revision() + 1));
                            throw new AssertionError("reused the retired authority identity");
                        } catch (ExecutionException refused) {
                            require(refused.status() == Status.REFUSED,
                                "old authority identity explicitly refused");
                        }
                        original.close();
                        nextGuide.close();
                        driveToArrival(next.plan().admit(NEW_EXECUTION), driver);
                    }
                }
            }
        }
    }

    private static void verifyRefusals(Path library, RegionalRoute route, RegionalWorld world,
        RegionalRefinement input, RegionalGeometry.Provider provider, AtomicInteger loads,
        Departure departure, Observation settled, AtomicBoolean rejectConnector, boolean moved)
        throws Exception {
        int before = loads.get();
        try (var wrongGoal = guide(library, START, BODY, 2);
            var wrongBody = guide(library, GOAL, BODY + 1, 2)) {
            expectRefusal(wrongGoal, input, provider, world, departure, Status.INVALID);
            expectRefusal(wrongBody, input, provider, world, departure, Status.INVALID);
        }
        var live = departure.observation();
        var stale = new Observation(live.body(), live.source(), settled.version() - 1, live.time(),
            live.state(), live.owner());
        expectRefusal(route, input, provider, world,
            new Departure(departure.previous(), stale, departure.connector()), Status.STALE);
        if (moved) {
            expectRefusal(route, input, provider, world,
                new Departure(departure.previous(), live, Optional.empty()), Status.STALE);
        }
        require(loads.get() == before,
            "wrong destination, body and stale departure are refused before loading");
        if (moved) {
            rejectConnector.set(true);
            expectRefusal(route, input, provider, world, departure, Status.REFUSED);
            rejectConnector.set(false);
            require(loads.get() == before + 2 && departure.previous().regionalResidentBytes() == 0,
                "connector rejection releases the candidate window and preserves the old stop");
        } else {
            try (var prepared = route.refineGeometryFromStop(input, provider, world, departure)) {
                require(prepare(prepared.plan()).status() == Status.READY,
                    "prepare admission freshness probe");
                var execution = prepared.plan().admit(NEW_EXECUTION);
                var rejected = execution.propose(stale, .25);
                require(rejected.command().isEmpty()
                        && rejected.report().issue() == Issue.STALE_OBSERVATION
                        && rejected.report().authority() == Authority.FREE,
                    "stale admission cannot claim the stopped body");
            }
        }
    }

    static void run(Path library) throws Exception {
        run(library, DetailKind.GROUND, false);
        run(library, DetailKind.VOLUME, true);
    }
}

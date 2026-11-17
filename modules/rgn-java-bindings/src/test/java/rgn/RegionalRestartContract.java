// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;
import rgn.RegionalRouteContract.DetailKind;
import rgn.RegionalRouteContract.Host;
import rgn.RegionalCatalogueContract.SelectedHost;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.MovementValidator;
import rgn.movement.Observation;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan.Report;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.regional.RegionalGeometry;
import rgn.navigation.regional.RegionalMovementReference;
import rgn.navigation.regional.RegionalRefinement.Departure;
import rgn.navigation.regional.RegionalRefinementInput;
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
    private static final long WORK = 1_000_000;
    private static final long TRANSFER_BYTES = 4096;
    private static final Revision OLD_EXECUTION = new Revision(54, 1);
    private static final Revision NEW_EXECUTION = new Revision(55, 1);
    private static final Revision CONNECTOR = new Revision(82, 1);
    private static final RegionalMovementReference RETURN =
        new RegionalMovementReference("réancrage", CONNECTOR);

    private RegionalRestartContract() {}

    private static void require(boolean condition, String detail) {
        if (!condition) {
            throw new AssertionError(detail);
        }
    }

    private static RegionalRoute guide(Path library, long goal, long body, long revision)
        throws Exception {
        return guide(library, goal, body, revision, null);
    }

    private static RegionalRoute guide(Path library, long goal, long body, long revision,
                                       RegionalMovementReference movement) throws Exception {
        var common = RegionalRouteContract.input(SearchStrategy.DIJKSTRA, true, 2);
        var input = new Input(new Revision(common.topology().identity(), revision), START, goal,
            body, common.strategy(), common.complete(), common.limits());
        var host = new Host(false, false, 0L, goal);
        var route = RegionalRoute.open(library, input,
                                       movement == null ? host : new SelectedHost(host, movement));
        var result = finish(route);
        if (result.status() != Status.READY) {
            route.close();
            throw new AssertionError(
                "guide for departure did not reach its abstract goal: " + result.status());
        }
        return route;
    }

    private static Report expectRefusal(RegionalRoute route, RegionalRefinementInput input,
                                        RegionalGeometry.Provider provider, RegionalWorld world,
                                        Departure departure, Status expected) {
        try (var unexpected = route.refineGeometryFromStop(input, provider, world, departure)) {
            throw new AssertionError("expected " + expected + " for stopped departure");
        } catch (PlanningException refusal) {
            require(refusal.report().status() == expected,
                "stopped departure expected " + expected + " but got " + refusal.report());
            return refusal.report();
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

    private static CubicMovement connector() {
        return new CubicMovement(CONNECTOR, 2, 4, 4, 2, 0, 2, 1, 0, 0, MovementMetric.SPATIAL,
                                 Contact.ENDPOINT_SUPPORT, EndpointSupport.ANY);
    }

    private static NavigationProfile profile(DetailKind kind, RegionalMovementReference movement) {
        if (movement == null)
            return RegionalRouteContract.refinementProfile(2048);
        var source = nativeRegion(new Revision(100, 1), kind).region().source();
        var local = switch (source) {
            case RegionalGeometry.Ground ground ->
                new NavigationProfile.NamedMove(movement.key(), ground.moves().getFirst(),
                                                OptionalDouble.empty());
            case RegionalGeometry.Volume volume ->
                new NavigationProfile.NamedMove(
                    movement.key(), volume.moves().getFirst().movement(), OptionalDouble.of(8));
        };
        try (var builder = NavigationProfile.profile(
                 NavigationContextContract.chainSettings(WORK, 65536, 0, 65536, 2))) {
            return builder
                .movements(List.of(local, new NavigationProfile.NamedMove(RETURN.key(), connector(),
                                                                          OptionalDouble.empty())),
                           List.of(movement.key(), RETURN.key()))
                .routing(SearchStrategy.DIJKSTRA)
                .execution(new PreparationSettings(.001, .001, .001, .25))
                .limits(new NavigationProfile.Limits(2048, 2048, LOAD_BYTES, 4096, 4096, 8, 65536,
                                                     65536, 4096))
                .resolve(new Revision(201, 1));
        }
    }

    private static RegionalRefinement.Profiled
    profiled(RegionalRefinement input, NavigationProfile profile, long work, long transferBytes) {
        return new RegionalRefinement.Profiled(
            input.world(), input.window(), input.gravity(), profile,
            new RegionalRefinement.WindowLimits(work, 4096, transferBytes, LOAD_BYTES));
    }

    private static void run(Path library, DetailKind kind, boolean moved, boolean selected)
        throws Exception {
        var loads = new AtomicInteger();
        RegionalMovementReference movement =
            selected ? new RegionalMovementReference(
                           "régional", new Revision(kind == DetailKind.GROUND ? 80 : 81, 1))
                     : null;
        RegionalGeometry.Provider provider =
            selected ? RegionalCatalogueContract.provider(kind, movement, loads)
                     : (region, bytes, work) -> {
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
        try (var profile = profile(kind, movement);
             var originalWorld = RegionalWorld.open(library, WORLD, REST, validator);
             var originalGuide = guide(library, GOAL, BODY, 1, movement);
             var original = originalGuide.refineGeometry(
                 0,
                 selected ? profiled(originalInput, profile, WORK, TRANSFER_BYTES) : originalInput,
                 provider, originalWorld)) {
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
            try (var nextGuide = guide(library, GOAL, BODY, 2, movement)) {
                var unconfirmed = new Departure(execution, driver.current, Optional.empty());
                int before = loads.get();
                expectRefusal(nextGuide,
                              selected ? profiled(originalInput, profile, WORK, TRANSFER_BYTES)
                                       : originalInput,
                              provider, originalWorld, unconfirmed, Status.AUTHORITY_UNRESOLVED);
                require(loads.get() == before, "unconfirmed stop never loads detail");
                execution.acknowledge(driver.apply(stop, null));
                var proof = execution.regionalStop().orElseThrow();
                require(proof.observation().equals(driver.current) && proof.destination() == GOAL
                        && proof.topologyIdentity() == nextGuide.report().topology().identity()
                        && execution.regionalResidentBytes() == 0,
                    "confirmed stop retains only the original destination and observation");
                if (moved) {
                    driver.revise();
                }
                var input = new RegionalRefinement(driver.current.source(), new Revision(50, 2),
                    REST, originalInput.settings(), originalInput.limits());
                var departure =
                    selected ? Departure.selected(execution, driver.current, RETURN, 2)
                             : new Departure(execution, driver.current,
                                             moved ? Optional.of(connector()) : Optional.empty());
                try (var world = RegionalWorld.open(library, input.world(), REST, validator)) {
                    var refinement = selected ? profiled(input, profile, WORK, TRANSFER_BYTES)
                                              : new RegionalRefinement.Profiled(
                                                    input.world(), input.window(), input.gravity(),
                                                    profile, input.windowLimits());
                    if (selected) {
                        verifySelection(nextGuide, world, input, refinement, provider, loads,
                                        departure, rejectConnector);
                    } else {
                        verifyRefusals(library, nextGuide, world, input, provider, loads, departure,
                                       proof.observation(), rejectConnector, moved);
                    }
                    try (var next = nextGuide.refineGeometryFromStop(refinement, provider, world,
                                                                     departure)) {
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

    private static void verifySelection(RegionalRoute route, RegionalWorld world,
                                        RegionalRefinement original,
                                        RegionalRefinement.Profiled refinement,
                                        RegionalGeometry.Provider provider, AtomicInteger loads,
                                        Departure departure, AtomicBoolean rejectConnector) {
        var previous = departure.previous();
        var observed = departure.observation();
        var proof = previous.regionalStop().orElseThrow();
        int before = loads.get();
        expectRefusal(route, refinement, provider, world,
                      Departure.selected(previous, observed,
                                         new RegionalMovementReference("absent", CONNECTOR), 2),
                      Status.UNSUPPORTED);
        expectRefusal(route, refinement, provider, world,
                      Departure.selected(previous, observed,
                                         new RegionalMovementReference(
                                             RETURN.key(), new Revision(CONNECTOR.identity(), 2)),
                                         2),
                      Status.STALE);
        expectRefusal(route, refinement, provider, world,
                      Departure.selected(previous, observed, RETURN, 3), Status.UNSUPPORTED);
        expectRefusal(route, refinement, provider, world,
                      new Departure(previous, observed, Optional.of(connector())),
                      Status.UNSUPPORTED);
        expectRefusal(route, profiled(original, refinement.profile(), WORK, 0), provider, world,
                      departure, Status.MEMORY_LIMIT);
        var report =
            expectRefusal(route, profiled(original, refinement.profile(), 10, TRANSFER_BYTES),
                          provider, world, departure, Status.WORK_LIMIT);
        require(
            report.work() > 0 && report.work() <= 10 && loads.get() == before &&
                previous.regionalStop().orElseThrow().equals(proof),
            "key quotas are charged to preparation without loading or changing the stopped authority");
        rejectConnector.set(true);
        expectRefusal(route, refinement, provider, world, departure, Status.REFUSED);
        rejectConnector.set(false);
        require(loads.get() == before + 2 && previous.regionalStop().orElseThrow().equals(proof),
                "a selected connector requires physical acceptance in the newer world");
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
        run(library, DetailKind.GROUND, false, false);
        run(library, DetailKind.VOLUME, true, false);
        run(library, DetailKind.GROUND, true, true);
        run(library, DetailKind.VOLUME, true, true);
    }
}

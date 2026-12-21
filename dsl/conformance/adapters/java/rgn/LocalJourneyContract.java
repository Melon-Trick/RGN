// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import static rgn.JourneyPilot.BODY;
import static rgn.JourneyPilot.BYTES;
import static rgn.JourneyPilot.DESTINATION;
import static rgn.JourneyPilot.LIMITS;
import static rgn.JourneyPilot.STEP;
import static rgn.JourneyPilot.WORK;
import static rgn.JourneyPilot.require;

import example.LocalJourney;
import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.concurrent.FutureTask;
import rgn.JniMixedJourneyContract.Case;
import rgn.JniMixedJourneyContract.Exit;
import rgn.JniMixedJourneyContract.Pilot;
import rgn.ReceiptTarget.Fault;
import rgn.dsl.LocalHost;
import rgn.dsl.LocalHost.ReentrantCallException;
import rgn.dsl.Rgn;
import rgn.dsl.Trip;
import rgn.dsl.navigation.Frame;
import rgn.geometry.Vec3;
import rgn.mission.MissionStatus;
import rgn.mission.Robot;
import rgn.mission.RobotJourney;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.NavigationStop;
import rgn.navigation.profile.NavigationProfile;

public final class LocalJourneyContract {
    private enum Probe { NORMAL, RECOVER, INTERRUPT, STATIONARY, THREAD, REENTRANT }

    private static RobotJourney.Actuation target(RobotJourney.Target pilot) {
        return new RobotJourney.Actuation(pilot, WORK, BYTES,
                                          Optional.of(new RobotJourney.Sampling(WORK, BYTES)));
    }

    private static void denied(Class<? extends RuntimeException> expected, LocalHost host, Trip trip,
                               Rgn.Travel travel, Frame frame) {
        for (Runnable operation : List.<Runnable>of(trip::close, trip::cancel,
                 () -> trip.tick(frame), trip::phase, host::recover, travel::start,
                 () -> Rgn.runtime().host(host).build())) {
            try {
                operation.run();
                throw new AssertionError("T29 accepted illegal access");
            } catch (RuntimeException failure) {
                require(expected.isInstance(failure), "T29 wrong access diagnostic");
            }
        }
    }

    private static void accessProbe(Probe probe, ReceiptTarget driver, LocalHost host, Trip trip,
                                    Rgn.Travel travel, Frame frame) throws Exception {
        if (probe == Probe.THREAD) {
            var check = new FutureTask<>(() -> denied(WrongThreadException.class, host, trip, travel, frame), null);
            Thread.ofPlatform().start(check);
            check.get();
        } else if (probe == Probe.REENTRANT) {
            driver.duringSubmit = () -> denied(ReentrantCallException.class, host, trip, travel, frame);
        }
    }

    private static Receipt run(Case scenario, NavigationContext world, NavigationProfile profile,
                               Probe probe, Fault fault, Receipt previous)
        throws Exception {
        var pilot = probe == Probe.STATIONARY ? new Pilot(scenario, scenario.start())
            : previous == null ? new Pilot(scenario)
                               : new Pilot(scenario, previous.execution().identity() + 1);
        var departure = pilot.observed().state();
        var reference = pilot.fresh();
        var directTarget = new ReceiptTarget(reference, fault, previous);
        var driver = new ReceiptTarget(pilot, fault, previous);
        long owner = previous == null ? 51 : 52;
        var host = new LocalHost(owner, BODY, profile, world, pilot, target(driver), LIMITS, WORK, 0);
        require(Rgn.runtime().build().status() == MissionStatus.INVALID_INPUT &&
                    host.recover().status() == MissionStatus.REFUSED, "missing owner");
        var opened = Robot.builder(owner, BODY).usingProfile(profile).in(world).host(reference)
                         .navigateTo(DESTINATION, LIMITS, WORK, 0, Optional.of(target(directTarget)));
        try (var direct = opened.journey().orElseThrow();
             var engine = Rgn.runtime().host(host).build().orThrow();
             var robot = engine.robot(host.body()).build().orThrow()) {
            require(engine.robot(BODY + 1).build().status() == MissionStatus.INVALID_INPUT,
                    "unknown body");
            var travel = robot.travelTo(DESTINATION);
            Trip trip = LocalJourney.start(host, DESTINATION);
            try {
                accessProbe(probe, driver, host, trip, travel, new Frame(0, pilot.observed(), STEP, WORK, Optional.empty()));
                require(travel.start().status() == MissionStatus.REFUSED &&
                            host.recover().status() == MissionStatus.REFUSED, "exclusive access");
                if (probe == Probe.INTERRUPT) {
                    var expected = direct.tick(0, reference.observed(), STEP, 0);
                    var actual = trip.tick(new Frame(0, pilot.observed(), STEP, 0, Optional.empty()));
                    require(expected.equals(actual) && actual.status() == MissionStatus.WORK_LIMIT &&
                                actual.phase() == RobotJourney.Phase.PLANNING &&
                                actual.command().isEmpty() && !trip.finished() && pilot.effects.isEmpty(),
                            "T05 exhausted grant must leave the same journey open");
                }
                boolean recovered = false;
                for (int i = 0; i < 256 && !direct.finished(); ++i) {
                    var expected = direct.tick(i, reference.observed(), STEP, WORK);
                    var frame = new Frame(i, pilot.observed(), STEP, WORK, Optional.empty());
                    var actual = LocalJourney.onFrame(trip, frame);
                    driver.verifyStep(actual);
                    directTarget.verifyStep(expected);
                    require(actual.phase() == expected.phase() && actual.status() == expected.status()
                                && actual.event() == expected.event() && actual.command().isEmpty()
                                && expected.command().isEmpty() && actual.navigation() == expected.navigation()
                                && driver.pending() == directTarget.pending() && trip.failure() == direct.failure(),
                            "same step and first cause");
                    if (driver.pending()) {
                        var report = trip.navigation().orElseThrow().execution().orElseThrow();
                        require(report.pendingSequence() == 2, "original movement remains pending");
                        if (fault == Fault.TAKEOVER) {
                            direct.cancel();
                            trip.cancel();
                        }
                    }
                    require(pilot.effects.equals(reference.effects) &&
                                pilot.checks().equals(reference.checks()), "same observed delivery");
                    if (scenario.initial() == Domain.VOLUME && pilot.effects.size() == 1) {
                        require(departure.velocity().equals(new Vec3(0, 1, 0)) &&
                                    departure.support().isEmpty() &&
                                    pilot.observed().state().equals(departure), "T02 observed departure");
                    }
                    if (probe == Probe.RECOVER && !recovered && pilot.observed().owner().isPresent()) {
                        trip.close();
                        trip.close();
                        require(travel.start().status() == MissionStatus.REFUSED &&
                                    pilot.observed().owner().isPresent(), "no implicit stop");
                        trip = host.recover().orThrow();
                        recovered = true;
                    }
                }
                var plan = direct.navigation().orElseThrow().planning().orElseThrow();
                if (fault == Fault.TAKEOVER) {
                    var limits = new NavigationStop.Limits(BYTES, BYTES);
                    try (var proof = trip.stopped(limits).orElseThrow();
                         var expected = direct.stopped(limits).orElseThrow()) {
                        require(trip.phase() == RobotJourney.Phase.CANCELLED &&
                                    proof.info().equals(expected.info()) &&
                                    proof.info().observation().equals(pilot.observed()),
                                "same confirmed handover");
                    }
                } else if (probe == Probe.STATIONARY) {
                    var report = trip.navigation().orElseThrow().execution().orElseThrow();
                    require(trip.phase() == RobotJourney.Phase.ARRIVED && pilot.effects.isEmpty() &&
                                report.arrival().orElseThrow().state().equals(departure),
                            "T01 observed arrival without movement");
                } else {
                    reference.verify(direct, plan);
                }
                require(driver.duringSubmit == null && trip.finished() && trip.phase() == direct.phase() &&
                            trip.navigation().orElseThrow().planning().orElseThrow().equals(plan) &&
                            recovered == (probe == Probe.RECOVER), "same settlement and planning report");
                if (probe == Probe.NORMAL)
                    pilot.emit();
                System.out.println("PASS " + scenario + " " + probe + " " + fault + " effects=" + pilot.effects.size());
            } finally {
                trip.close();
            }
            require(host.recover().status() == MissionStatus.REFUSED &&
                        travel.start().status() == MissionStatus.REFUSED, "settled identity");
            directTarget.verifiedAdvance();
            return driver.verifiedAdvance();
        }
    }

    public static void main(String[] args) throws Exception {
        NavigationContext.load(Path.of(args[0]));
        int id = 0;
        try (var profile = JniMixedJourneyContract.profile()) {
            for (var exit : Exit.values()) {
                for (var initial : List.of(Domain.GROUND, Domain.VOLUME)) {
                    try (var world = JniMixedJourneyContract.scene(initial, exit)) {
                        var scenario = new Case(++id, initial, exit);
                        var receipt = run(scenario, world, profile, Probe.NORMAL, Fault.NONE, null);
                        if (initial == Domain.GROUND && exit == Exit.VERIFIED) {
                            for (var probe : List.of(Probe.RECOVER, Probe.INTERRUPT, Probe.STATIONARY,
                                                      Probe.THREAD, Probe.REENTRANT))
                                run(scenario, world, profile, probe, Fault.NONE, null);
                            for (var fault : Fault.values()) {
                                if (fault != Fault.NONE)
                                    run(new Case(fault.scenario, initial, exit), world, profile, Probe.NORMAL, fault,
                                        fault == Fault.LATE ? receipt : null);
                            }
                        }
                    }
                }
            }
        }
    }
}

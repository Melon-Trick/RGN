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
import rgn.dsl.LocalHost;
import rgn.dsl.Rgn;
import rgn.dsl.Trip;
import rgn.dsl.navigation.Frame;
import rgn.geometry.Vec3;
import rgn.mission.MissionStatus;
import rgn.mission.RobotJourney;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.profile.NavigationProfile;

public final class LocalJourneyContract {
    private enum Probe { NORMAL, RECOVER, INTERRUPT, STATIONARY }

    private static RobotJourney.Actuation target(Pilot pilot) {
        return new RobotJourney.Actuation(pilot, WORK, BYTES,
                                          Optional.of(new RobotJourney.Sampling(WORK, BYTES)));
    }

    private static void wrongThread(Trip trip) throws Exception {
        var check = new FutureTask<>(() -> {
            try {
                trip.close();
                return false;
            } catch (IllegalStateException expected) {
                return expected.getMessage().contains("owner thread");
            }
        });
        Thread.ofPlatform().start(check);
        require(check.get(), "wrong-thread close");
    }

    private static void run(Case scenario, NavigationContext world, NavigationProfile profile,
                            Probe probe)
        throws Exception {
        var pilot = probe == Probe.STATIONARY ? new Pilot(scenario, scenario.start())
                                               : new Pilot(scenario);
        var departure = pilot.observed().state();
        var reference = pilot.fresh();
        var host = new LocalHost(51, BODY, profile, world, pilot, target(pilot), LIMITS, WORK, 0);
        require(Rgn.runtime().build().status() == MissionStatus.INVALID_INPUT &&
                    host.recover().status() == MissionStatus.REFUSED, "missing owner");
        var opened = reference.builder(world, profile).navigateTo(
            DESTINATION, LIMITS, WORK, 0, Optional.of(target(reference)));
        try (var direct = opened.journey().orElseThrow();
             var engine = Rgn.runtime().host(host).build().orThrow();
             var robot = engine.robot(host.body()).build().orThrow()) {
            require(engine.robot(BODY + 1).build().status() == MissionStatus.INVALID_INPUT,
                    "unknown body");
            var travel = robot.travelTo(DESTINATION);
            Trip trip = LocalJourney.start(host, DESTINATION);
            try {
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
                    require(actual.equals(expected) && actual.command().isEmpty() &&
                                actual.cause().isEmpty() && trip.failure() == direct.failure(),
                            "same step and first cause");
                    require(pilot.effects.equals(reference.effects) &&
                                pilot.checks().equals(reference.checks()), "same observed delivery");
                    if (scenario.initial() == Domain.VOLUME && pilot.effects.size() == 1) {
                        require(departure.velocity().equals(new Vec3(0, 1, 0)) &&
                                    departure.support().isEmpty() &&
                                    pilot.observed().state().equals(departure), "T02 observed departure");
                    }
                    if (probe == Probe.RECOVER && !recovered && pilot.observed().owner().isPresent()) {
                        wrongThread(trip);
                        trip.close();
                        trip.close();
                        require(travel.start().status() == MissionStatus.REFUSED &&
                                    pilot.observed().owner().isPresent(), "no implicit stop");
                        trip = host.recover().orThrow();
                        recovered = true;
                    }
                }
                var plan = direct.navigation().orElseThrow().planning().orElseThrow();
                if (probe == Probe.STATIONARY) {
                    var report = trip.navigation().orElseThrow().execution().orElseThrow();
                    require(trip.phase() == RobotJourney.Phase.ARRIVED && pilot.effects.isEmpty() &&
                                report.arrival().orElseThrow().state().equals(departure),
                            "T01 observed arrival without movement");
                } else {
                    reference.verify(direct, plan);
                }
                require(trip.finished() && trip.phase() == direct.phase() &&
                            trip.navigation().orElseThrow().planning().orElseThrow().equals(plan) &&
                            recovered == (probe == Probe.RECOVER), "same settlement and planning report");
                if (probe == Probe.NORMAL)
                    pilot.emit();
                System.out.println("PASS " + scenario + " " + probe + " effects=" + pilot.effects.size());
            } finally {
                trip.close();
            }
            require(host.recover().status() == MissionStatus.REFUSED &&
                        travel.start().status() == MissionStatus.REFUSED, "settled identity");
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
                        run(scenario, world, profile, Probe.NORMAL);
                        if (initial == Domain.GROUND && exit == Exit.VERIFIED) {
                            run(scenario, world, profile, Probe.RECOVER);
                            run(scenario, world, profile, Probe.INTERRUPT);
                            run(scenario, world, profile, Probe.STATIONARY);
                        }
                    }
                }
            }
        }
    }
}

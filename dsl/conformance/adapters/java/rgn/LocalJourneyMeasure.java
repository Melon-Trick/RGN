// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import static rgn.JourneyPilot.BODY;
import static rgn.JourneyPilot.BYTES;
import static rgn.JourneyPilot.DESTINATION;
import static rgn.JourneyPilot.LIMITS;
import static rgn.JourneyPilot.STEP;
import static rgn.JourneyPilot.WORK;
import static rgn.JourneyPilot.require;

import com.sun.management.ThreadMXBean;
import example.LocalJourney;
import java.lang.management.ManagementFactory;
import java.nio.file.Path;
import java.util.Optional;
import rgn.JniMixedJourneyContract.Case;
import rgn.JniMixedJourneyContract.Exit;
import rgn.JniMixedJourneyContract.Pilot;
import rgn.dsl.LocalHost;
import rgn.dsl.navigation.Frame;
import rgn.mission.MissionStatus;
import rgn.mission.RobotJourney;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.profile.NavigationProfile;

/** Use identical physical input and timing boundaries for both public Java clients. */
public final class LocalJourneyMeasure {
    private static void sample(NavigationContext world, NavigationProfile profile,
                               ThreadMXBean bean, boolean facade) {
        var pilot = new Pilot(new Case(1, Domain.GROUND, Exit.VERIFIED));
        var target = new RobotJourney.Actuation(pilot, WORK, BYTES,
                                                Optional.of(new RobotJourney.Sampling(WORK, BYTES)));
        long allocated = bean.getCurrentThreadAllocatedBytes();
        long cpu = bean.getCurrentThreadCpuTime();
        long start = System.nanoTime(), first = start, motion = start;
        try (var direct = facade ? null : pilot.builder(world, profile)
                 .navigateTo(DESTINATION, LIMITS, WORK, 0, Optional.of(target)).journey().orElseThrow();
             var trip = facade ? LocalJourney.start(
                 new LocalHost(51, BODY, profile, world, pilot, target, LIMITS, WORK, 0), DESTINATION)
                               : null) {
            for (int i = 0; i < 256 && !(facade ? trip.finished() : direct.finished()); ++i) {
                var update = facade
                    ? LocalJourney.onFrame(trip, new Frame(i, pilot.observed(), STEP, WORK, Optional.empty()))
                    : direct.tick(i, pilot.observed(), STEP, WORK);
                require(update.status() == MissionStatus.READY && update.command().isEmpty()
                            && update.cause().isEmpty(), "delivery failed");
                if (first == start && !pilot.effects.isEmpty())
                    first = System.nanoTime();
                if (motion == start && pilot.observed().time() > 0)
                    motion = System.nanoTime();
            }
            long elapsed = System.nanoTime() - start;
            cpu = bean.getCurrentThreadCpuTime() - cpu;
            allocated = bean.getCurrentThreadAllocatedBytes() - allocated;
            var navigation = (facade ? trip.navigation() : direct.navigation()).orElseThrow();
            var plan = navigation.planning().orElseThrow();
            require((facade ? trip.phase() : direct.phase()) == RobotJourney.Phase.ARRIVED &&
                        navigation.execution().orElseThrow().arrival().isPresent() &&
                        pilot.observed().owner().isEmpty() && motion != start &&
                        pilot.effects.size() == 69, "missing terminal evidence");
            System.out.printf("sample 1 0 %d %d %d %d %d %d %d %d %d%n",
                first - start, motion - start, elapsed, cpu, allocated, plan.planningWork(),
                plan.memory().sourceResidentBytes(), pilot.checks().total(), pilot.effects.size());
        }
    }

    public static void main(String[] args) throws Exception {
        NavigationContext.load(Path.of(args[0]));
        boolean facade = switch (args[1]) {
            case "dsl" -> true;
            case "direct" -> false;
            default -> throw new IllegalArgumentException("Expected direct or dsl");
        };
        int rounds = Integer.parseInt(args[2]);
        var bean = ManagementFactory.getPlatformMXBean(ThreadMXBean.class);
        try (var profile = JniMixedJourneyContract.profile();
             var world = JniMixedJourneyContract.scene(Domain.GROUND, Exit.VERIFIED)) {
            for (int i = 0; i < rounds; ++i)
                sample(world, profile, bean, facade);
        }
    }
}

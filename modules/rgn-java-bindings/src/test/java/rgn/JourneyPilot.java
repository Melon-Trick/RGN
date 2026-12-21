// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import com.sun.management.ThreadMXBean;
import java.lang.management.ManagementFactory;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.function.IntFunction;
import rgn.mission.MissionCondition.Predicate;
import rgn.mission.MissionCondition.Reading;
import rgn.mission.MissionInstance;
import rgn.mission.MissionInstance.ObservationView;
import rgn.mission.MissionStatus;
import rgn.mission.MissionValue;
import rgn.mission.Robot;
import rgn.mission.RobotHost;
import rgn.mission.RobotJourney;
import rgn.mission.RobotTrace;
import rgn.movement.Observation;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution.SampleResult;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.ProfileComposition;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchStrategy;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.JourneyPilot.BODY;
import static rgn.JourneyPilot.BYTES;
import static rgn.JourneyPilot.DESTINATION;
import static rgn.JourneyPilot.STEP;
import static rgn.JourneyPilot.WORK;
import static rgn.JourneyPilot.WORLD;
import static rgn.JourneyPilot.require;

/** Shared receipt delivery and actuator-free verification for journey fixtures. */
abstract class JourneyPilot<E> implements RobotHost, RobotJourney.Target {
    static final long WORK = 1000000, BYTES = 1 << 20, BODY = 41;
    static final Revision WORLD = new Revision(53, 1);
    static final MissionValue DESTINATION = MissionValue.integer(2);
    static final double STEP = .125;
    static final RobotJourney.Limits LIMITS = new RobotJourney.Limits(
        new Robot.Limits(new MissionInstance.Limits(2, BYTES, BYTES, 0, 0), 16 * BYTES, 2, BYTES,
                         WORK, WORK, 64, BYTES, BYTES),
        BYTES, BYTES, BYTES);
    static void require(boolean valid, String message) {
        if (!valid)
            throw new AssertionError(message);
    }

    final List<E> effects = new ArrayList<>();
    abstract void emit();
    double interval() { return STEP; }
    final int id;
    JourneyPilot(int id) { this.id = id; }
    abstract Observation observed();
    abstract void restore(Observation value);
    abstract JourneyPilot<E> fresh();
    record Checks(int live, int planning) {
        int total() { return live + planning; }
    }
    abstract Checks checks();
    abstract RobotTrace.Scenario scenario();
    abstract Receipt apply(Command command, Optional<SampleResult> samples);
    abstract void verify(RobotJourney journey, Robot.Planning result);
    @Override
    public Reading read(Predicate predicate, ObservationView view, QueryContext context) {
        throw new AssertionError("Unexpected predicate");
    }
    @Override
    public Receipt submit(Command command, Optional<SampleResult> samples, QueryContext context) {
        require(context.consume(1), "physical credit");
        return apply(command, samples);
    }
    @Override
    public Receipt reconcile(Revision execution, long sequence, QueryContext context) {
        throw new AssertionError("Unexpected lost receipt");
    }
    Robot.Builder builder(NavigationContext context, NavigationProfile profile) {
        return Robot.builder(51, BODY).usingProfile(profile).in(context).host(this);
    }
    private int replay(NavigationContext context, NavigationProfile profile, RobotJourney journey,
                       RobotTrace.Limits limits) {
        var capture = journey.capture();
        require(capture.status() == RobotTrace.Status.COMPLETE, "capture journey");
        var offline = fresh();
        var input = new RobotTrace.Replay(capture.bytes(), scenario(), limits, 512 * WORK,
                                          (now, o, step, events) -> {
                                              require(events.length == 0, "unexpected event");
                                              offline.restore(o);
                                              return Optional.of(new RobotTrace.Restored());
                                          });
        var report =
            offline.builder(context, profile).replayTo(DESTINATION, LIMITS, WORK, 0, input);
        require(report.status() == RobotTrace.Status.COMPLETE &&
                    report.receipts() == effects.size() && offline.effects.isEmpty() &&
                    offline.checks().equals(checks()),
                "isolated replay " + report);
        return capture.bytes().length;
    }
    private enum Delivery { TARGET, RECORDED, CAPTURED }

    long run(NavigationContext context, NavigationProfile profile, Delivery delivery,
             ThreadMXBean bean, boolean measure) {
        boolean automatic = delivery != Delivery.RECORDED;
        boolean capture = delivery != Delivery.TARGET;
        var trace = new RobotTrace.Limits(1 << 18, 1);
        long thread = Thread.currentThread().threadId();
        long allocated = bean.getThreadAllocatedBytes(thread), cpu = bean.getCurrentThreadCpuTime();
        long start = System.nanoTime(), first = start, motion = start;
        var target =
            automatic ? Optional.of(new RobotJourney.Actuation(
                            this, WORK, BYTES, Optional.of(new RobotJourney.Sampling(WORK, BYTES))))
                      : Optional.<RobotJourney.Actuation>empty();
        var opened = builder(context, profile).navigateTo(DESTINATION, LIMITS, WORK, 0, target);
        try (var journey = opened.journey().orElseThrow()) {
            if (capture)
                require(journey.startRecording(scenario(), trace) == RobotTrace.Status.READY,
                        "start capture");
            for (int i = 0; i < 256 && !journey.finished(); ++i) {
                var next = journey.tick(i, observed(), interval(), WORK);
                if (next.cause().isPresent())
                    throw new AssertionError("journey callback", next.cause().orElseThrow());
                if (next.command().isPresent()) {
                    require(!automatic, "single dispatch");
                    var cmd = next.command().orElseThrow();
                    var samples =
                        cmd.kind() == CommandKind.ADVANCE
                            ? Optional.of(journey.samplePending(cmd.sequence(), WORLD, WORK, BYTES))
                            : Optional.<SampleResult>empty();
                    require(journey.receiveMovement(apply(cmd, samples), WORK).status() ==
                                MissionStatus.READY,
                            "receipt");
                }
                if (first == start && !effects.isEmpty())
                    first = System.nanoTime();
                if (motion == start && observed().time() > 0)
                    motion = System.nanoTime();
            }
            long elapsed = System.nanoTime() - start;
            cpu = bean.getCurrentThreadCpuTime() - cpu;
            allocated = bean.getThreadAllocatedBytes(thread) - allocated;
            var result =
                journey.navigation()
                    .flatMap(Robot.Navigation::planning)
                    .orElseThrow(()
                                     -> new AssertionError("Missing planning report for journey " +
                                                           id + " in " + journey.phase()));
            verify(journey, result);
            int written = capture && !measure ? replay(context, profile, journey, trace) : 0;
            if (measure)
                System.out.printf(
                    "sample %d %d %d %d %d %d %d %d %d %d %d%n", id, delivery.ordinal(),
                    first - start, motion - start, elapsed, cpu, allocated, result.planningWork(),
                    result.memory().sourceResidentBytes(), checks().total(), effects.size());
            else if (!automatic)
                System.out.println("journey trace " + id + " " + written);
            return result.planningWork();
        }
    }
    static long scaled(double x) { return x < 0 ? -Math.round(-x * 1e6) : Math.round(x * 1e6); }
    static NavigationProfile sourceProfile(Revision profile, double step) {
        // The source already owns its model catalogue. Staging a second
        // movement selection would give the same physical edge two owners.
        try (
            var builder = NavigationProfile.profile(new ProfileComposition.Settings(
                new ProfileComposition.Revisions(new Revision(60, 1), profile, new Revision(73, 3)),
                new NavigationProfile.SetupLimits(WORK, BYTES, 8, 1024, BYTES, BYTES),
                new ProfileComposition.CaptureLimits(256, 8, 8, 16, 16, BYTES),
                new ProfileComposition.StagingLimits(4096, 8, 65536, 8), 128, BYTES, 32, 65536))) {
            return builder.routing(SearchStrategy.A_STAR)
                .repair(new NavigationProfile.RepairSettings(
                    new Revision(73, 2), IncrementalStrategy.LPA_STAR, 1 << 18, 32))
                .execution(new PreparationSettings(1e-7, 1e-7, 1e-7, step))
                .limits(new NavigationProfile.Limits(512, 4096, BYTES, 65536, 4096, 16, 1 << 18,
                                                     1 << 18, 4096))
                .resolveForSource();
        }
    }

    static void exercise(String[] args, NavigationContext context, NavigationProfile profile,
                         int cases, IntFunction<? extends JourneyPilot<?>> factory) {
        var bean = ManagementFactory.getPlatformMXBean(ThreadMXBean.class);
        for (int id = 1; id <= cases; ++id) {
            if (args[1].equals("journey")) {
                var automatic = factory.apply(id);
                var recorded = factory.apply(id);
                var captured = factory.apply(id);
                long work = recorded.run(context, profile, Delivery.RECORDED, bean, false);
                require(automatic.run(context, profile, Delivery.TARGET, bean, false) == work &&
                            captured.run(context, profile, Delivery.CAPTURED, bean, false) ==
                                work &&
                            automatic.effects.equals(recorded.effects) &&
                            captured.effects.equals(recorded.effects) &&
                            automatic.checks().equals(recorded.checks()) &&
                            captured.checks().equals(recorded.checks()),
                        "same controls");
                recorded.emit();
            } else {
                var delivery = switch (args[1]) {
                    case "target" -> Delivery.TARGET;
                    case "recorded" -> Delivery.RECORDED;
                    case "captured" -> Delivery.CAPTURED;
                    default -> throw new IllegalArgumentException("mode");
                };
                for (int i = 0; i < Integer.parseInt(args[2]); ++i)
                    factory.apply(id).run(context, profile, delivery, bean, true);
            }
        }
    }
}

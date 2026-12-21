// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import com.sun.management.ThreadMXBean;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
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
import rgn.navigation.context.NavigationContext;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution.SampleResult;
import rgn.navigation.profile.NavigationProfile;
import rgn.support.QueryContext;
import rgn.support.Revision;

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
    final int id;
    JourneyPilot(int id) { this.id = id; }
    abstract Observation observed();
    abstract void restore(Observation value);
    abstract JourneyPilot<E> fresh();
    abstract int checks();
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
                    offline.checks() == checks(),
                "isolated replay " + report);
        return capture.bytes().length;
    }
    long run(NavigationContext context, NavigationProfile profile, boolean automatic,
             ThreadMXBean bean, boolean measure) {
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
            if (!automatic)
                require(journey.startRecording(scenario(), trace) == RobotTrace.Status.READY,
                        "start capture");
            for (int i = 0; i < 256 && !journey.finished(); ++i) {
                var next = journey.tick(i, observed(), STEP, WORK);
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
            int written = !automatic && !measure ? replay(context, profile, journey, trace) : 0;
            if (measure)
                System.out.printf("sample %d %d %d %d %d %d %d %d %d %d %d%n", id,
                                  automatic ? 0 : 1, first - start, motion - start, elapsed, cpu,
                                  allocated, result.planningWork(),
                                  result.memory().sourceResidentBytes(), checks(), effects.size());
            else if (!automatic)
                System.out.println("journey trace " + id + " " + written);
            return result.planningWork();
        }
    }
    static long scaled(double x) { return x < 0 ? -Math.round(-x * 1e6) : Math.round(x * 1e6); }
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import com.sun.management.ThreadMXBean;
import java.io.IOException;
import java.lang.management.ManagementFactory;
import java.nio.file.Path;
import java.util.Optional;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.MovementCoverage;
import rgn.movement.MovementModel;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.MovementTrajectory;
import rgn.movement.TrajectoryBounds;
import rgn.navigation.NavigationFrame;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.navigation.search.SearchSpace.Context;
import rgn.support.Revision;
import rgn.support.Status;

/** Two real expansions, parallel actions with distinct durations, then observed execution. */
final class MovementBoundaryBenchmark {
    private static final boolean FRAMED = Boolean.getBoolean("rgn.benchmark.frame");
    private static final long BYTES = 1 << 20;
    private static final Revision EXECUTION = new Revision(501, 1);
    private enum Outcome { ARRIVE, BLOCK, FAULT, EXHAUST, CANCEL }
    private static void check(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }

    private static final class Source extends JniMovementSourceContract.Host {
        final Transition[][] edges;
        long offers, stops, offerNs;
        boolean offering;
        Source(int fan) {
            edges = new Transition[2][fan];
            var leg = transition(0);
            for (int row = 0; row < edges.length; ++row) {
                if (row > 0)
                    leg = transition(leg.target());
                var request = leg.request();
                for (int i = 0; i < fan; ++i) {
                    var variant = new MovementModel.Request(request.initial(), request.terminal(),
                                                            request.body(), 1.0 + i / (double)fan);
                    edges[row][i] = new Transition(leg.from(), leg.target(), row * fan + i,
                                                   leg.model(), variant);
                }
            }
        }
        @Override
        public Availability expand(long id, Sink sink, Context context) {
            expands++;
            context.consume(1);
            if (id == edges[1][0].target())
                return Availability.READY;
            var choices = edges[id == 0 ? 0 : 1];
            long start = System.nanoTime();
            offering = true;
            try {
                for (var edge : choices) {
                    offers++;
                    if (!sink.offer(edge)) {
                        stops++;
                        break;
                    }
                }
            } finally {
                offering = false;
                offerNs += System.nanoTime() - start;
            }
            return Availability.READY;
        }
        @Override
        public Lookup describe(long action, Context context) {
            describes++;
            context.consume(1);
            int fan = edges[0].length;
            return new Lookup(Availability.READY,
                              Optional.of(edges[(int)action / fan][(int)action % fan]));
        }
    }

    private static final class Validator extends JniMovementSourceContract.World {
        final int parts;
        final Outcome outcome;
        final Source source;
        final TrajectoryBounds batch;
        long queries, validationNs, boundsNs, nestedNs;
        double checksum;
        Validator(Source source, int parts, Outcome outcome) {
            this.source = source;
            this.parts = parts;
            batch = Boolean.getBoolean("rgn.benchmark.batch") ? new TrajectoryBounds(parts) : null;
            this.outcome = outcome;
            error = new IllegalArgumentException("injected validator failure");
        }
        @Override
        public Check validate(MovementModel.Candidate candidate, MovementTrajectory path) {
            long start = System.nanoTime();
            validates++;
            try {
                if (outcome == Outcome.FAULT && validates == 2)
                    throw error;
                if (outcome == Outcome.EXHAUST && validates == 2)
                    path.consume(path.remainingWork() + 1);
                var phase = candidate.phase();
                double duration = phase.duration();
                double min = phase.initial().position().x(), max = phase.terminal().position().x();
                long first = System.nanoTime();
                boolean depleted = outcome == Outcome.EXHAUST && validates == 2;
                if (batch != null) {
                    batch.clear();
                    for (int i = 0; i < parts; ++i)
                        batch.add(duration * i / parts, duration * (i + 1) / parts);
                    var report = batch.query(path);
                    check(depleted ? report.status() == Status.WORK_LIMIT && report.completed() == 0
                                   : report.status() == Status.READY && report.completed() == parts,
                          "batch prefix");
                }
                for (int i = 0; i < parts; ++i) {
                    var query = batch == null
                                    ? path.bounds(duration * i / parts, duration * (i + 1) / parts)
                                    : null;
                    queries++;
                    if (depleted) {
                        check(query == null || query.status() == Status.WORK_LIMIT, "latched work");
                        break;
                    }
                    var box = batch == null ? query.value().orElseThrow() : batch.get(i);
                    check(box.minimum().x() >= min - 1e-6 && box.maximum().x() <= max + 1e-6 &&
                              box.minimum().y() == 0 && box.maximum().y() == 0,
                          "trajectory outside flat free corridor");
                    checksum += box.maximum().x() - box.minimum().x();
                }
                boundsNs += System.nanoTime() - first;
                boolean blocked = outcome == Outcome.BLOCK;
                return new Check(blocked ? MovementStatus.REFUSED : MovementStatus.READY,
                                 blocked ? MovementRefusal.COLLISION : MovementRefusal.NONE,
                                 MovementCoverage.WHOLE_MOVEMENT, candidate.source());
            } finally {
                long elapsed = System.nanoTime() - start;
                validationNs += elapsed;
                if (source.offering)
                    nestedNs += elapsed;
            }
        }
    }

    private static void run(Source source, NativeContext context, NativeProfile profile,
                            Validator world, ThreadMXBean bean, boolean output) {
        source.offers = source.stops = source.offerNs = source.states = source.describes = 0;
        world.validates = 0;
        world.queries = world.boundsNs = world.validationNs = world.nestedNs = 0;
        world.checksum = 0;
        long id = Thread.currentThread().threadId();
        long bytes = bean.getThreadAllocatedBytes(id), cpu = bean.getCurrentThreadCpuTime();
        long start = System.nanoTime();
        var built = JniMovementSourceContract.open(context, profile, world,
                                                   new NativePlan.Limits(1000000, BYTES, BYTES));
        long opened = System.nanoTime();
        try (var plan = built.plan().orElseThrow()) {
            int steps = world.outcome == Outcome.CANCEL ? 1 : 1000;
            var report =
                FRAMED ? plan.advanceFrame(new NavigationFrame.Limits(steps, 1000000000)).report()
                       : plan.advance(steps);
            long ready = System.nanoTime();
            long offer = source.offerNs - world.nestedNs;
            long validate = world.validationNs - world.boundsNs, bounds = world.boundsNs;
            int calls = world.validates;
            long count = world.queries;
            long admitted = 0, command = 0, moved = 0, arrived = 0;
            switch (world.outcome) {
            case CANCEL -> {
                check(report.status() == Status.PLANNING && source.offers == source.edges[0].length,
                      "bounded expansion before cancellation");
                check(plan.cancel().status() == Status.CANCELLED && plan.sequence().isEmpty() &&
                          world.validates == calls && world.queries == count,
                      "cancel without further queries or publication");
            }
            case ARRIVE -> {
                check(report.status() == Status.READY, "planning");
                var sequence = plan.sequence().orElseThrow();
                check(sequence.phases() == 2 && sequence.duration() == 2 && sequence.cost() == 6,
                      "optimal sequence");
                var host =
                    new ExecutionDriver(sequence.body(), sequence.source(), sequence.initial());
                check(plan.admit(EXECUTION).committed(), "admission");
                admitted = System.nanoTime() - ready;
                var begin = JniExecutionContract.command(plan.propose(host.current, .25));
                command = System.nanoTime() - start;
                check(begin.kind() == CommandKind.BEGIN && begin.before().equals(host.current),
                      "first command");
                plan.acknowledge(JniExecutionContract.apply(plan, host, begin));
                var step = JniExecutionContract.command(plan.propose(host.current, .25));
                plan.acknowledge(JniExecutionContract.apply(plan, host, step));
                check(step.kind() == CommandKind.ADVANCE &&
                          Math.abs(host.current.state().position().x() - .25) <= 1e-12,
                      "first observed movement");
                moved = System.nanoTime() - start;
                JniExecutionContract.finish(plan, host);
                arrived = System.nanoTime() - start;
                var observed = host.current.state();
                var goal = sequence.terminal();
                check(Math.abs(observed.position().x() - goal.position().x()) <= 1e-12 &&
                          Math.abs(observed.velocity().x() - goal.velocity().x()) <= 1e-12 &&
                          observed.position().y() == 0 && observed.position().z() == 0 &&
                          observed.velocity().y() == 0 && observed.velocity().z() == 0 &&
                          observed.support().equals(goal.support()) &&
                          observed.hostState() == goal.hostState(),
                      "arrival");
            }
            case BLOCK ->
                check(report.status() == Status.NO_PATH && source.offers == source.edges[0].length,
                      "all blocked");
            case FAULT ->
                check(report.status() == Status.CALLBACK_FAILURE &&
                          report.failure().orElseThrow() == world.error,
                      "original callback cause");
            case EXHAUST -> check(report.status() == Status.WORK_LIMIT, "exhausted query");
            }
            if (world.outcome == Outcome.FAULT || world.outcome == Outcome.EXHAUST)
                check(source.offers == 2 && calls == 2 && source.stops == 1, "consumer stop");
            cpu = bean.getCurrentThreadCpuTime() - cpu;
            bytes = bean.getThreadAllocatedBytes(id) - bytes;
            if (output)
                System.out.printf(
                    "row %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %s%n",
                    opened - start, ready - opened, offer, validate, bounds, admitted, command,
                    moved, arrived, cpu, bytes, report.work(), report.peakBytes(),
                    report.residentBytes(), source.offers, calls, count, source.stops,
                    world.validates, world.queries, Double.toHexString(world.checksum));
        }
    }
    public static void main(String[] args) throws IOException {
        NativeLibrary.load(Path.of(args[0]));
        var source = new Source(Integer.parseInt(args[1]));
        var world = new Validator(source, Integer.parseInt(args[2]), Outcome.valueOf(args[3]));
        check(world.parts > 0 && Integer.parseInt(args[4]) > 0, "positive parts and runs");
        int count = Integer.parseInt(args[4]);
        var bean = ManagementFactory.getPlatformMXBean(ThreadMXBean.class);
        try (var context = JniMovementSourceContract.context(source);
             var profile = JniMovementSourceContract.profile("rgn.astar")) {
            for (int i = 0; i < count; ++i)
                run(source, context, profile, world, bean, args.length == 5 || i == count - 1);
        }
    }
}

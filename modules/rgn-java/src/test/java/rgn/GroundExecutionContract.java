// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.GroundExecution.Authority;
import rgn.GroundExecution.Command;
import rgn.GroundExecution.CommandKind;
import rgn.GroundExecution.Disposition;
import rgn.GroundExecution.Event;
import rgn.GroundExecution.Issue;
import rgn.GroundExecution.Observation;
import rgn.GroundExecution.Phase;
import rgn.GroundExecution.Receipt;
import rgn.GroundExecution.References;
import rgn.GroundPlanner.Plan;
import rgn.GroundPlanner.PlanningException;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Contact;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;
import rgn.GroundSequenceRequest.SampledMove;
import rgn.GroundSequenceRequest.SampledStep;

final class GroundExecutionContract {
    private static final double STEP = .125;
    private static final long SAMPLE_WORK = 16;
    private static final long PLAN_WORK = 4_000_000;
    private static final Vec3 REST = new Vec3(0, 0, 0);
    private static final Revision EXECUTION = new Revision(5, 1);

    private GroundExecutionContract() {}

    static void run(GroundPlanner planner) {
        declaredSequence(planner);
        sampledSequence(planner);
        arrival(planner, 8, null);
        arrival(planner, 3, null);
        alreadyThere(planner);
        interruption(planner);
        unknown(planner);
        stale(planner);
        System.out.println("PASS Java Ground arrival, transition, braking, pending receipt, stale world");
    }

    private static void declaredSequence(GroundPlanner planner) {
        var request = GroundContract.request(12, 1024, PLAN_WORK);
        var junction = new State(new Vec3(4, .5, 0), new Vec3(1, 0, 0), request.start().support(), 0);
        var phases = List.of(new GroundSequenceRequest.Phase(0, junction, 1.5),
            new GroundSequenceRequest.Phase(0, request.goal(), 2));
        var sequence = new GroundSequenceRequest(request.world(), request.request(), request.body(), request.gravity(),
            request.start(), request.goal(), request.moves(), phases,
            new GroundSequenceRequest.Settings(1e-6, 1e-6, 1e-6, STEP),
            new GroundSequenceRequest.Limits(PLAN_WORK, 1024, 1, 2, 1 << 18, 1 << 20, 1 << 20, 1 << 18));
        try (var plan = planner.prepare(sequence, new GroundContract.Host(.5))) {
            check(plan.report().phases() == 2 && plan.advance(0).duration() == 3.5
                && plan.phase(0).orElseThrow().terminal().equals(junction)
                && plan.phase(0).orElseThrow().duration() == 1.5, "declared physical junction and duration");
            var host = new Driver(request);
            var execution = plan.admit(EXECUTION);
            int transitions = 0;
            for (int index = 0; index < 40 && execution.report().phase() != Phase.COMPLETED; ++index) {
                var command = execution.propose(host.current, STEP).command().orElseThrow();
                if (command.kind() == CommandKind.TRANSITION) {
                    check(Math.abs(command.before().state().velocity().x() - junction.velocity().x()) < 1e-6,
                        "the declared velocity survives the observed junction");
                    ++transitions;
                }
                execution.acknowledge(host.apply(command, references(execution, command)));
            }
            check(transitions == 1 && execution.report().arrival().orElseThrow().equals(host.current)
                && Math.abs(host.current.state().position().x() - request.goal().position().x()) < 1e-6
                && Math.abs(host.current.state().velocity().x()) < 1e-6,
                "declared sequence observed under one owner");
        }
        try (var rejected = planner.prepare(sequence, new GroundContract.Host(1))) {
            throw new AssertionError("Prepared a declared body collision: " + rejected.report());
        } catch (PlanningException error) {
            check(error.report().status() == Status.COLLISION, "declared body collision status");
        }
        System.out.println("PASS Java declared sequence, observed junction, and whole-body refusal");
    }

    private static void sampledSequence(GroundPlanner planner) {
        var base = GroundContract.request(12, 1024, PLAN_WORK);
        var junction = new State(new Vec3(3, .5, 0), REST, base.start().support(), 0);
        var apex = new State(new Vec3(5, 1.5, 0), new Vec3(2, 1, 0), OptionalLong.empty(), 9);
        var steps = List.of(new SampledStep(apex, new Bounds(junction.position(), new Vec3(5, 1.5, 0))),
            new SampledStep(base.goal(), new Bounds(new Vec3(5, .5, 0), new Vec3(7, 1.5, 0))));
        var buffered = new ArrayList<>(steps);
        var host = new SampledHost(false);
        try (var plan = planner.prepare(sampledRequest(base, junction, buffered, 8192), host)) {
            check(plan.report().phases() == 2 && plan.report().duration() == 3 && plan.report().cost() == 3
                && host.sampledChecks == 1, "mixed plan uses shared phase cost and validation");
            buffered.clear();
            var driver = new Driver(base);
            var execution = plan.admit(EXECUTION);
            for (var kind : List.of(CommandKind.BEGIN, CommandKind.ADVANCE, CommandKind.TRANSITION)) {
                var command = execution.propose(driver.current, 1).command().orElseThrow();
                check(command.kind() == kind, "mixed command order");
                var result = execution.acknowledge(driver.apply(command, references(execution, command)));
                check(result.authority() == Authority.OWNED, "junction preserves the same owner");
            }
            for (var observed : List.of(apex, base.goal())) {
                var command = execution.propose(driver.current, 1).command().orElseThrow();
                var end = references(execution, command).end();
                check(end.position().equals(observed.position()) && end.velocity().equals(observed.velocity())
                    && end.hostState() == observed.hostState(), "native trace survived closure of the input arena");
                driver.current = new Observation(base.body(), base.world(), driver.current.version() + 1,
                    driver.current.time() + 1, observed,
                    command.finalAdvance() ? Optional.empty() : Optional.of(EXECUTION));
                execution.acknowledge(new Receipt(command.execution(), command.sequence(), Disposition.APPLIED,
                    Issue.NONE, Status.READY, Optional.of(driver.current)));
            }
            check(execution.report().arrival().orElseThrow().equals(driver.current) && host.sampledChecks == 2,
                "same execution observes the landing after fresh validation at the junction");
        }
        var blocked = new SampledHost(true);
        expectSampledFailure(planner, sampledRequest(base, junction, steps, 8192), blocked, Status.COLLISION);
        check(blocked.sampledChecks == 1, "sampled enclosure reached the physical callback");
        var limited = new SampledHost(false);
        expectSampledFailure(planner, sampledRequest(base, junction, steps, 4096), limited, Status.MEMORY_LIMIT);
        expectSampledFailure(planner, sampledRequest(base, junction, List.of(), 8192), limited, Status.INVALID);
        check(limited.sampledChecks == 0, "invalid and over-budget traces were refused before callbacks");
        System.out.println("PASS Java mixed sampled sequence, owned data, collision, and quotas");
    }

    private static GroundSequenceRequest sampledRequest(GroundRequest base, State junction,
                                                         List<SampledStep> steps, long bytes) {
        var sampled = new SampledMove(new Revision(7, 1), junction, steps, Contact.TAKEOFF_AND_LANDING, 2, 0, 4096);
        return new GroundSequenceRequest(base.world(), base.request(), base.body(), base.gravity(),
            base.start(), base.goal(), base.moves(), List.of(sampled),
            List.of(new GroundSequenceRequest.Phase(0, junction, 1), new GroundSequenceRequest.Phase(1, base.goal(), 2)),
            new GroundSequenceRequest.Settings(1e-6, 1e-6, 1e-6, 2),
            new GroundSequenceRequest.Limits(PLAN_WORK, bytes, 2, 2, 1 << 18, 1 << 20, 1 << 20, 1 << 18));
    }

    private static void expectSampledFailure(GroundPlanner planner, GroundSequenceRequest request,
                                             GroundHost host, Status expected) {
        try (var plan = planner.prepare(request, host)) {
            throw new AssertionError("Expected sampled refusal, got " + plan.report());
        } catch (PlanningException error) {
            check(error.report().status() == expected, "sampled status " + error.report());
        }
    }

    private static final class SampledHost implements GroundHost {
        private final boolean blocked;
        private int sampledChecks;

        private SampledHost(boolean blocked) {
            this.blocked = blocked;
        }

        @Override
        public Sample sample(int polygon, Vec3 point, long availableWork) {
            throw new AssertionError("Declared plans do not sample a mesh");
        }

        @Override
        public Validation validate(long body, GroundPlanner.Phase phase, Bounds bounds, long availableWork) {
            check(body == 42 && availableWork > 0, "bounded physical validation");
            if (phase.model().identity() == 7) {
                ++sampledChecks;
                check(phase.contact() == Contact.TAKEOFF_AND_LANDING
                    && bounds.minimum().equals(new Vec3(3, .5, 0))
                    && bounds.maximum().equals(new Vec3(7, 1.5, 0)), "complete sweep reaches host validation");
                return new Validation(blocked ? Status.COLLISION : Status.READY, 1);
            }
            check(phase.contact() == Contact.CONTINUOUS_SUPPORT, "existing cubic phase still validates");
            return new Validation(Status.READY, 1);
        }
    }

    private static void alreadyThere(GroundPlanner planner) {
        var base = GroundContract.request(12, 1024, PLAN_WORK);
        var request = new GroundRequest(base.world(), base.request(), base.body(), base.mesh(),
            base.gravity(), base.start(), base.start(), base.moves(), base.settings(), base.limits());
        try (var plan = ready(planner, request)) {
            var host = new Driver(request);
            var result = plan.admit(EXECUTION).propose(host.current, STEP);
            check(result.command().isEmpty() && result.report().phase() == Phase.COMPLETED
                && result.report().arrival().orElseThrow().equals(host.current) && host.effects == 0,
                "arrival of an empty path is observed without effects");
        }
    }

    static void measure(GroundPlanner planner) {
        for (int warmup = 0; warmup < 24; ++warmup) {
            arrival(planner, 8, null);
        }
        var timing = new Timing();
        for (int journey = 0; journey < 64; ++journey) {
            arrival(planner, 8, timing);
        }
        check(timing.proposals == 1088 && timing.samples == 1024 && timing.receipts == 1088,
            "measured all calls for 64 observed arrivals");
        System.out.printf(Locale.ROOT,
            "MEASURE Ground journeys=64 propose=%d/%.3f_us sample=%d/%.3f_us receipt=%d/%.3f_us%n",
            timing.proposals, timing.proposeNanos / (1000.0 * timing.proposals),
            timing.samples, timing.sampleNanos / (1000.0 * timing.samples),
            timing.receipts, timing.receiptNanos / (1000.0 * timing.receipts));
    }

    private static void arrival(GroundPlanner planner, double generationDistance, Timing timing) {
        var request = GroundContract.request(12, 1024, PLAN_WORK, generationDistance);
        try (var plan = ready(planner, request)) {
            long phases = plan.report().phases();
            var host = new Driver(request);
            var execution = plan.admit(EXECUTION);
            int transitions = 0;
            for (int index = 0; index < 128 && execution.report().phase() != Phase.COMPLETED; ++index) {
                long begin = timing == null ? 0 : System.nanoTime();
                var command = execution.propose(host.current, STEP).command().orElseThrow();
                if (timing != null) {
                    timing.proposeNanos += System.nanoTime() - begin;
                    ++timing.proposals;
                }
                if (command.kind() == CommandKind.TRANSITION) {
                    ++transitions;
                }
                begin = timing == null ? 0 : System.nanoTime();
                var reference = references(execution, command);
                if (timing != null && reference != null) {
                    timing.sampleNanos += System.nanoTime() - begin;
                    ++timing.samples;
                }
                var receipt = host.apply(command, reference);
                begin = timing == null ? 0 : System.nanoTime();
                var report = execution.acknowledge(receipt);
                if (timing != null) {
                    timing.receiptNanos += System.nanoTime() - begin;
                    ++timing.receipts;
                }
                check(report.phase() == Phase.ACTIVE || report.phase() == Phase.COMPLETED,
                    "confirmed progress " + report);
            }
            var report = execution.report();
            check(report.phase() == Phase.COMPLETED && report.authority() == Authority.FREE
                && report.arrival().orElseThrow().equals(host.current)
                && host.current.state().position().equals(request.goal().position())
                && host.current.state().velocity().equals(REST), "observed Ground arrival");
            check(transitions == phases - 1 && (generationDistance == 8 || transitions > 0),
                "same owner between phases");
        }
    }

    private static void interruption(GroundPlanner planner) {
        var request = GroundContract.request(12, 1024, PLAN_WORK);
        try (var plan = ready(planner, request)) {
            var host = new Driver(request);
            var execution = plan.admit(EXECUTION);
            step(execution, host);
            step(execution, host);
            check(host.current.state().velocity().x() > 0, "host moving before stop");
            expectRetained(plan);
            var before = host.current;
            host.revise();
            var requested = execution.requestInterruption();
            check(requested.phase() == Phase.NEEDS_INTERRUPTION && requested.authority() == Authority.OWNED,
                "stop requested while host remains owned");
            var command = execution.propose(host.current, STEP).command().orElseThrow();
            check(command.kind() == CommandKind.INTERRUPT, "physical stop command");
            var report = execution.acknowledge(host.apply(command, null));
            check(report.phase() == Phase.INTERRUPTED && report.authority() == Authority.FREE
                && host.current.time() > before.time() && host.current.state().velocity().equals(REST)
                && host.current.state().position().x() > before.state().position().x(),
                "observed braking and release");
        }
    }

    private static void unknown(GroundPlanner planner) {
        var request = GroundContract.request(12, 1024, PLAN_WORK);
        try (var plan = ready(planner, request)) {
            var host = new Driver(request);
            var execution = plan.admit(EXECUTION);
            step(execution, host);
            var advance = execution.propose(host.current, STEP).command().orElseThrow();
            var denied = execution.samplePending(advance.sequence(), host.current.source(), 0);
            check(denied.status() == Status.WORK_LIMIT && denied.references().isEmpty(), "host sample quota");
            var staleSource = new Revision(host.current.source().identity(),
                host.current.source().revision() + 1);
            check(execution.samplePending(advance.sequence(), staleSource, SAMPLE_WORK).status()
                == Status.STALE, "stale host reference");
            var applied = host.apply(advance, references(execution, advance));
            var receipt = new Receipt(advance.execution(), advance.sequence(), Disposition.UNKNOWN,
                Issue.NONE, Status.READY, Optional.empty());
            var waiting = execution.acknowledge(receipt);
            check(waiting.authority() == Authority.UNKNOWN && waiting.pendingSequence() == advance.sequence(),
                "unknown result retains command identity");
            expectRetained(plan);
            check(execution.propose(host.current, STEP).command().isEmpty(), "pending command not replayed");
            var wrong = new Receipt(applied.execution(), applied.sequence() + 1, applied.disposition(),
                applied.issue(), applied.movement(), applied.observation());
            check(execution.acknowledge(wrong).event() == Event.IGNORED, "receipt key");
            var invalid = new Receipt(applied.execution(), applied.sequence(), Disposition.APPLIED,
                Issue.NONE, Status.READY, Optional.of(advance.before()));
            check(execution.acknowledge(invalid).issue() == Issue.INVALID_RECEIPT
                && execution.report().authority() == Authority.UNKNOWN, "invalid observation retains authority");
            execution.requestInterruption();
            check(execution.acknowledge(applied).authority() == Authority.OWNED && host.effects == 2,
                "reconcile without second application");
            step(execution, host);
            check(execution.report().phase() == Phase.INTERRUPTED, "pending stop resolved");
        }
    }

    private static void stale(GroundPlanner planner) {
        var request = GroundContract.request(12, 1024, PLAN_WORK);
        try (var plan = ready(planner, request)) {
            var host = new Driver(request);
            var execution = plan.admit(EXECUTION);
            host.revise();
            var proposal = execution.propose(host.current, STEP);
            check(proposal.command().isEmpty() && proposal.report().movement() == Status.STALE
                && host.effects == 0, "stale source rejected before publication");
        }
        try (var plan = ready(planner, request)) {
            var host = new Driver(request);
            var execution = plan.admit(EXECUTION);
            var command = execution.propose(host.current, STEP).command().orElseThrow();
            host.revise();
            var result = execution.acknowledge(host.apply(command, null));
            check(result.event() == Event.DECLINED && result.movement() == Status.STALE
                && result.authority() == Authority.FREE && host.effects == 0,
                "changed source refused by host transaction");
        }
    }

    private static Plan ready(GroundPlanner planner, GroundRequest request) {
        var plan = planner.open(request, new GroundContract.Host(.5));
        try {
            for (int slice = 0; slice < 1024 && plan.report().status() == Status.PLANNING; ++slice) {
                plan.advance(8);
            }
            check(plan.report().status() == Status.READY, "plan prepared: " + plan.report());
            return plan;
        } catch (RuntimeException | Error error) {
            plan.close();
            throw error;
        }
    }

    private static void step(GroundExecution execution, Driver host) {
        var command = execution.propose(host.current, STEP).command().orElseThrow();
        execution.acknowledge(host.apply(command, references(execution, command)));
    }

    private static References references(GroundExecution execution, Command command) {
        if (command.kind() != CommandKind.ADVANCE) {
            return null;
        }
        var sampled = execution.samplePending(command.sequence(), command.before().source(), SAMPLE_WORK);
        check(sampled.status() == Status.READY && sampled.work() > 0, "explicit host sampling");
        return sampled.references().orElseThrow();
    }

    private static void expectRetained(Plan plan) {
        try {
            plan.close();
            throw new AssertionError("Released live execution authority");
        } catch (PlanningException error) {
            check(error.report().status() == Status.AUTHORITY_UNRESOLVED, "close status");
        }
    }

    private static void check(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }

    private static final class Timing {
        private long proposals, samples, receipts;
        private long proposeNanos, sampleNanos, receiptNanos;
    }

    private static final class Driver {
        private Observation current;
        private int effects;

        private Driver(GroundRequest request) {
            current = new Observation(request.body(), request.world(), 1, 0, request.start(),
                Optional.empty());
        }

        private void revise() {
            current = new Observation(current.body(),
                new Revision(current.source().identity(), current.source().revision() + 1),
                current.version() + 1, current.time(), current.state(), current.owner());
        }

        private Receipt apply(Command command, References references) {
            if (command.kind() != CommandKind.INTERRUPT
                && !command.before().source().equals(current.source())) {
                return new Receipt(command.execution(), command.sequence(), Disposition.DECLINED,
                    Issue.MOVEMENT_FAILURE, Status.STALE, Optional.of(current));
            }
            check(command.kind() == CommandKind.INTERRUPT
                ? command.before().body() == current.body() : command.before().equals(current),
                "host compare before effect");
            var state = current.state();
            double time = current.time();
            var owner = Optional.of(command.execution());
            switch (command.kind()) {
                case BEGIN -> check(current.owner().isEmpty(), "begin with free owner");
                case TRANSITION -> check(current.owner().equals(owner), "transition keeps owner");
                case ADVANCE -> {
                    check(current.owner().equals(owner), "advance uses same owner");
                    double dt = command.end() - command.begin();
                    var a = references.begin().acceleration();
                    var b = references.end().acceleration();
                    // The host integrates its own state under linearly varying
                    // acceleration. Position/velocity references are not receipts.
                    var position = add(add(state.position(), scale(state.velocity(), dt)),
                        scale(add(scale(a, 2), b), dt * dt / 6));
                    var velocity = add(state.velocity(), scale(add(a, b), dt / 2));
                    state = new State(position, velocity, state.support(), state.hostState());
                    time += dt;
                    if (command.finalAdvance()) {
                        owner = Optional.empty();
                    }
                }
                case INTERRUPT -> {
                    check(current.owner().equals(owner), "braking uses same owner");
                    double dt = Math.abs(state.velocity().x()) / 6;
                    var position = add(state.position(), scale(state.velocity(), dt / 2));
                    state = new State(position, REST, state.support(), state.hostState());
                    time += dt;
                    owner = Optional.empty();
                }
            }
            ++effects;
            current = new Observation(current.body(), current.source(), current.version() + 1,
                time, state, owner);
            return new Receipt(command.execution(), command.sequence(), Disposition.APPLIED,
                Issue.NONE, Status.READY, Optional.of(current));
        }

        private static Vec3 add(Vec3 a, Vec3 b) {
            return new Vec3(a.x() + b.x(), a.y() + b.y(), a.z() + b.z());
        }

        private static Vec3 scale(Vec3 value, double factor) {
            return new Vec3(value.x() * factor, value.y() * factor, value.z() * factor);
        }
    }
}

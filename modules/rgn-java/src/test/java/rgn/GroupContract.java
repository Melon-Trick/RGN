// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.GroundExecution.Authority;
import rgn.GroundExecution.Command;
import rgn.GroundExecution.CommandKind;
import rgn.GroundExecution.Disposition;
import rgn.GroundExecution.Issue;
import rgn.GroundExecution.Observation;
import rgn.GroundExecution.Phase;
import rgn.GroundExecution.Receipt;
import rgn.GroundPlanner;
import rgn.GroundPlanner.Plan;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Contact;
import rgn.GroundRequest.EndpointSupport;
import rgn.GroundRequest.Metric;
import rgn.GroundRequest.Move;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;
import rgn.GroupStart.Actor;
import rgn.GroupStart.Limits;
import rgn.GroupStart.Member;
import rgn.GroupStart.Separation;
import rgn.GroupStart.Snapshot;

import static rgn.ExecutionDriver.expectRetained;
import static rgn.ExecutionDriver.references;

public final class GroupContract {
    private static final Revision WORLD = new Revision(1, 1);
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final double STEP = .125;
    private static final double ERROR = 1e-6;
    private static final double BRAKE = .25, STOP_DURATION = .5;
    private static final Snapshot SNAPSHOT = new Snapshot(WORLD, new Revision(2, 1), new Revision(3, 1),
        new Bounds(new Vec3(-32, -32, -32), new Vec3(32, 32, 32)), 0, 0);
    private static final Separation SEPARATION = new Separation(2, 4, 1, .125);
    private static final Limits LIMITS = limits(65536, 1 << 18);

    private GroupContract() {}

    private enum Scenario { ARRIVAL, CROSSING, BRAKING, HOLDING }

    public static void main(String[] args) throws Exception {
        var planner = GroundPlanner.load(Path.of(args[0]));
        for (var scenario : Scenario.values()) {
            journey(planner, scenario);
        }
        externalTrace();
        System.out.println("group Java: continuous proof, independent actors, arrivals, braking, holds, receipts and quotas");
    }

    private static GroundSequenceRequest request(long body, double start, double goal, double lane) {
        var initial = supported(start, lane);
        var terminal = supported(goal, lane);
        var move = new Move(new Revision(5, 1), 10, 20, 10, 2, 0, 2, 1, 0, 0,
            Metric.SPATIAL, Contact.CONTINUOUS_SUPPORT, EndpointSupport.REQUIRED);
        return new GroundSequenceRequest(WORLD, new Revision(4, body), body, new Vec3(0, -10, 0),
            initial, terminal, List.of(move), List.of(new GroundSequenceRequest.Phase(0, terminal, 2)),
            new GroundSequenceRequest.Settings(ERROR, ERROR, ERROR, STEP),
            new GroundSequenceRequest.Limits(65536, 4096, 1, 1, 4096, 4096, 4096, 4096));
    }

    private static State supported(double x, double lane) {
        return new State(new Vec3(x, 0, lane), ZERO, OptionalLong.of(1), 0);
    }

    private static Observation observe(long body, State state) {
        return new Observation(body, WORLD, 1, 0, state, Optional.empty());
    }

    private static Actor actor(Observation observed, boolean velocity) {
        var p = observed.state().position();
        var half = .125;
        return new Actor(observed, new Bounds(new Vec3(p.x() - half, p.y() - half, p.z() - half),
            new Vec3(p.x() + half, p.y() + half, p.z() + half)), velocity);
    }

    private static Limits limits(long work, long bytes) {
        return new Limits(work, bytes, 3, 2, 2, 3, 12);
    }

    private static void verify(List<Actor> actors, List<Member> members, Limits limits, Status expected) {
        var result = GroupStart.verify(SNAPSHOT, actors, members, SEPARATION, limits);
        require(result.status() == expected && result.work() <= limits.work()
            && result.peakBytes() <= limits.maximumBytes(), "expected group proof " + expected + " got " + result);
    }

    private record TraceMotion(double accelerationX, double accelerationZ) {
        Vec3 point(double elapsed) {
            return new Vec3(2 * elapsed + .5 * accelerationX * elapsed * elapsed, 2,
                .5 * accelerationZ * elapsed * elapsed);
        }

        AvoidanceTrace.Trace trace(Observation self, Revision frame, double duration) {
            var terminal = new State(point(duration),
                new Vec3(2 + accelerationX * duration, 0, accelerationZ * duration), OptionalLong.empty(), 0);
            // All fixture trajectories are monotone over their complete interval.
            return new AvoidanceTrace.Trace(self, frame, terminal, 0, duration, ERROR,
                (begin, end, available) -> new GroupStop.BoundsResult(Status.READY,
                    new Bounds(point(begin), point(end)), 1));
        }
    }

    private static void externalTrace() {
        var self = observe(1, new State(new Vec3(0, 2, 0), new Vec3(2, 0, 0), OptionalLong.empty(), 0));
        var peer = observe(2, new State(new Vec3(2.2, 2, 0), ZERO, OptionalLong.empty(), 0));
        var actors = List.of(actor(self, true), actor(peer, false));
        var frame = SNAPSHOT.frame();
        var brake = new TraceMotion(-2, 0);
        var stop = brake.trace(self, frame, 1);
        verifyExternal(SNAPSHOT, actors, new TraceMotion(0, 0).trace(self, frame, 2), LIMITS, Status.UNSUPPORTED);
        verifyExternal(SNAPSHOT, actors, new TraceMotion(0, 4).trace(self, frame, 2), LIMITS, Status.READY);
        verifyExternal(SNAPSHOT, actors, stop, LIMITS, Status.READY);

        var changed = new Observation(self.body(), self.source(), self.version() + 1, self.time(),
            self.state(), self.owner());
        verifyExternal(SNAPSHOT, actors, brake.trace(changed, frame, 1), LIMITS, Status.STALE);
        verifyExternal(SNAPSHOT, actors, brake.trace(self, new Revision(3, 2), 1), LIMITS, Status.INVALID);
        var narrow = new Snapshot(WORLD, SNAPSHOT.population(), frame,
            new Bounds(new Vec3(-1, 1, -1), new Vec3(3, 3, 1)), 0, 0);
        verifyExternal(narrow, actors, stop, LIMITS, Status.UNSUPPORTED);
        var missing = new AvoidanceTrace.Trace(self, frame, stop.terminal(), 0, 1, ERROR,
            (begin, end, available) -> new GroupStop.BoundsResult(Status.MISSING_DATA, null, 1));
        verifyExternal(SNAPSHOT, actors, missing, LIMITS, Status.MISSING_DATA);
        var malformed = new AvoidanceTrace.Trace(self, frame, stop.terminal(), 0, 1, ERROR,
            (begin, end, available) -> new GroupStop.BoundsResult(Status.READY,
                new Bounds(new Vec3(0, 2, 0), new Vec3(0, 2, 0)), 1));
        verifyExternal(SNAPSHOT, actors, malformed, LIMITS, Status.CALLBACK_FAILURE);
        verifyExternal(SNAPSHOT, actors, stop, limits(1, LIMITS.maximumBytes()), Status.WORK_LIMIT);
        verifyExternal(SNAPSHOT, actors, stop, limits(LIMITS.work(), 1), Status.MEMORY_LIMIT);
    }

    private static void verifyExternal(Snapshot snapshot, List<Actor> actors, AvoidanceTrace.Trace trace,
                                       Limits limits, Status expected) {
        var result = AvoidanceTrace.verify(snapshot, actors, trace, new Separation(2, .25, .25, .04), limits);
        require(result.status() == expected && result.work() <= limits.work()
            && result.peakBytes() <= limits.maximumBytes(), "expected independent actor proof " + expected + " got " + result);
    }

    private static void journey(GroundPlanner planner, Scenario scenario) {
        boolean crossing = scenario == Scenario.CROSSING;
        boolean held = scenario == Scenario.HOLDING;
        var first = request(1, -2, 2, crossing ? 0 : -2);
        var second = request(2, 2, held ? 2 : -2, crossing ? 0 : 2);
        GroundHost validator = new GroundHost() {
            @Override
            public Sample sample(int polygon, Vec3 point, long available) {
                throw new AssertionError("Declared sequence needs no mesh sampler");
            }

            @Override
            public Validation validate(long body, GroundPlanner.Phase phase, Bounds bounds, long available) {
                require((body == 1 || body == 2) && phase.initial().support().isPresent()
                    && phase.terminal().support().isPresent() && bounds.minimum().y() == 0 && bounds.maximum().y() == 0,
                    "native phase remains supported");
                return new Validation(Status.READY, 1);
            }
        };
        try (var left = planner.prepare(first, validator); var right = planner.prepare(second, validator)) {
            var owners = List.of(left.admit(new Revision(6, 1)), right.admit(new Revision(6, 2)));
            var current = List.of(observe(1, first.start()), observe(2, second.start()));
            var actors = List.of(actor(current.get(0), true), actor(current.get(1), true));
            var commands = new ArrayList<Command>(owners.size());
            var members = new ArrayList<Member>(owners.size());
            for (int i = 0; i < owners.size(); ++i) {
                var command = owners.get(i).propose(current.get(i), STEP).command().orElseThrow();
                require(command.kind() == CommandKind.BEGIN && current.get(i).owner().isEmpty(),
                    "proposal precedes publication");
                commands.add(command);
                members.add(new Member(owners.get(i), command.execution(), command.sequence(), i, ERROR));
            }
            verify(actors, members, LIMITS, crossing ? Status.UNSUPPORTED : Status.READY);
            if (crossing) {
                for (int i = 0; i < owners.size(); ++i) {
                    var declined = receipt(commands.get(i), Disposition.DECLINED, Optional.of(current.get(i)));
                    require(owners.get(i).acknowledge(declined).authority() == Authority.FREE,
                        "refused lot has no host effects");
                }
                return;
            }
            var obsolete = current.get(1);
            var revised = new Observation(obsolete.body(), obsolete.source(), obsolete.version() + 1,
                obsolete.time(), obsolete.state(), obsolete.owner());
            verify(List.of(actors.get(0), actor(revised, true)), members, LIMITS, Status.STALE);
            verify(actors, members, limits(1, LIMITS.maximumBytes()), Status.WORK_LIMIT);
            verify(actors, members, limits(LIMITS.work(), 1), Status.MEMORY_LIMIT);
            var outside = observe(3, new State(new Vec3(0, 0, -2), ZERO, OptionalLong.empty(), 0));
            verify(List.of(actors.get(0), actors.get(1), actor(outside, false)), members, LIMITS, Status.UNSUPPORTED);

            current = List.of(begin(current.get(0), commands.get(0)), begin(current.get(1), commands.get(1)));
            var unknown = receipt(commands.get(0), Disposition.UNKNOWN, Optional.empty());
            require(owners.getFirst().acknowledge(unknown).authority() == Authority.UNKNOWN,
                "unknown begin retains the first body");
            expectRetained(left);
            verify(actors, members, LIMITS, Status.REFUSED);
            settle(owners, commands, current);

            if (scenario == Scenario.BRAKING || held) {
                current = drive(owners, commands, current, 4);
                stop(owners, commands, current, left, held);
                return;
            }
            current = drive(owners, commands, current, 16);
            for (int i = 0; i < owners.size(); ++i) {
                var report = owners.get(i).report();
                var end = report.arrival().orElseThrow();
                require(report.phase() == Phase.COMPLETED && report.authority() == Authority.FREE
                    && end.equals(current.get(i)) && end.time() == 2 && end.owner().isEmpty()
                    && Math.abs(end.state().position().x() - (i == 0 ? 2 : -2)) < ERROR,
                    "receipt-backed arrival for both bodies");
            }
        }
    }

    private static List<Observation> drive(List<GroundExecution> owners, List<Command> commands,
                                           List<Observation> current, int ticks) {
        for (int tick = 0; tick < ticks; ++tick) {
            commands.clear();
            var staged = new ArrayList<Observation>(owners.size());
            for (int i = 0; i < owners.size(); ++i) {
                var owner = owners.get(i);
                var command = owner.propose(current.get(i), STEP).command().orElseThrow();
                require(command.kind() == CommandKind.ADVANCE, "common-clock advance");
                commands.add(command);
                staged.add(advance(owner, command, current.get(i)));
            }
            require(staged.get(0).time() == staged.get(1).time(), "same observed clock");
            current = List.copyOf(staged);
            settle(owners, commands, current);
        }
        return current;
    }

    private static Vec3 brakePosition(State state, double time) {
        var p = state.position();
        double moving = Math.min(time, BRAKE);
        return new Vec3(p.x() + state.velocity().x() * moving * (1 - moving / (2 * BRAKE)), p.y(), p.z());
    }

    private static State applyBraking(State initial) {
        var position = initial.position();
        double x = position.x();
        double velocity = initial.velocity().x();
        for (double time = STEP; time <= STOP_DURATION; time += STEP) {
            double next = time < BRAKE ? initial.velocity().x() * (1 - time / BRAKE) : 0;
            x += (velocity + next) * STEP / 2;
            velocity = next;
        }
        return new State(new Vec3(x, position.y(), position.z()), new Vec3(velocity, 0, 0),
            initial.support(), initial.hostState());
    }

    private static GroupStop.Member brakeMember(GroundExecution owner, Command applied,
                                                Observation observation, int index) {
        var initial = observation.state();
        var terminal = new State(brakePosition(initial, STOP_DURATION), ZERO, initial.support(), initial.hostState());
        return new GroupStop.Member(owner, applied.execution(), applied.sequence(), index, ERROR, terminal,
            (begin, end, work) -> {
                require(begin >= 0 && begin <= end && end <= STOP_DURATION, "closed trace interval");
                var a = brakePosition(initial, begin);
                var b = brakePosition(initial, end);
                return new GroupStop.BoundsResult(Status.READY, a.x() <= b.x() ? new Bounds(a, b) : new Bounds(b, a), 1);
            });
    }

    private static void verifyStop(Snapshot snapshot, List<Actor> actors, List<GroupStop.Member> members,
                                   Limits limits, Status expected) {
        var proof = GroupStop.verify(snapshot, actors, members, STOP_DURATION, SEPARATION, limits);
        require(proof.status() == expected && proof.work() <= limits.work() && proof.peakBytes() <= limits.maximumBytes(),
            "expected bounded stop proof " + expected + " got " + proof);
    }

    private static void stop(List<GroundExecution> owners, List<Command> commands, List<Observation> current,
                             Plan left, boolean held) {
        var time = current.getFirst().time();
        var snapshot = new Snapshot(WORLD, new Revision(2, 2), SNAPSHOT.frame(), SNAPSHOT.coverage(), time, time);
        var actors = List.of(actor(current.get(0), true), actor(current.get(1), true));
        var first = brakeMember(owners.get(0), commands.get(0), current.get(0), 0);
        var second = brakeMember(owners.get(1), commands.get(1), current.get(1), 1);
        var members = List.of(first, second);
        require(current.getFirst().state().velocity().x() > 0
            && (held ? current.get(1).state().velocity().equals(ZERO) : current.get(1).state().velocity().x() < 0),
            "physical boundary includes a moving or held second actor");
        if (!held) {
            var old = current.getFirst();
            var revised = new Observation(old.body(), old.source(), old.version() + 1, time, old.state(), old.owner());
            verifyStop(snapshot, List.of(actor(revised, true), actors.get(1)), members, LIMITS, Status.STALE);
            verifyStop(snapshot, actors, members, limits(1, LIMITS.maximumBytes()), Status.WORK_LIMIT);
            var narrow = new Snapshot(WORLD, snapshot.population(), snapshot.frame(),
                new Bounds(new Vec3(-2, -1, -3), new Vec3(2, 1, 3)), time, time);
            verifyStop(narrow, actors, members, LIMITS, Status.UNSUPPORTED);
            var outsider = new Observation(3, WORLD, 1, time, first.terminal(), Optional.empty());
            verifyStop(snapshot, List.of(actors.get(0), actors.get(1), actor(outsider, false)), members,
                LIMITS, Status.UNSUPPORTED);
            var invalid = new State(first.terminal().position(), new Vec3(1, 0, 0), first.terminal().support(), 0);
            var movingTerminal = new GroupStop.Member(first.owner(), first.execution(), first.receiptSequence(),
                first.actorIndex(), first.trackingError(), invalid, first.trace());
            verifyStop(snapshot, actors, List.of(movingTerminal, second), LIMITS, Status.INVALID);
            var marker = new IllegalStateException("missing trace interval");
            var failing = new GroupStop.Member(first.owner(), first.execution(), first.receiptSequence(),
                first.actorIndex(), first.trackingError(), first.terminal(), (begin, end, work) -> { throw marker; });
            try {
                GroupStop.verify(snapshot, actors, List.of(failing, second), STOP_DURATION, SEPARATION, LIMITS);
                throw new AssertionError("Expected callback failure");
            } catch (IllegalStateException failure) {
                require(failure.getCause() == marker, "native callback failure preserves its cause");
            }
        }
        verifyStop(snapshot, actors, members, LIMITS, Status.READY);
        commands.clear();
        var staged = new ArrayList<Observation>(owners.size());
        for (int i = 0; i < owners.size(); ++i) {
            var owner = owners.get(i);
            var before = current.get(i);
            var member = members.get(i);
            require(owner.requestInterruption().interruptionRequested(), "explicit stop request");
            var command = owner.propose(before, STEP).command().orElseThrow();
            require(command.kind() == CommandKind.INTERRUPT && command.sequence() == member.receiptSequence() + 1
                && command.before().equals(before) && command.execution().equals(member.execution()),
                "publish only the stop belonging to the proved boundary");
            commands.add(command);
            var stopped = applyBraking(before.state());
            require(stopped.equals(member.terminal()), "host integrates the proved braking and hold");
            staged.add(new Observation(before.body(), before.source(), before.version() + 1, time + STOP_DURATION,
                stopped, Optional.empty()));
        }
        var observed = List.copyOf(staged);
        var unknown = receipt(commands.getFirst(), Disposition.UNKNOWN, Optional.empty());
        require(owners.getFirst().acknowledge(unknown).authority() == Authority.UNKNOWN, "unknown stop pins owner");
        expectRetained(left);
        require(owners.getFirst().propose(observed.getFirst(), STEP).command().isEmpty(), "no duplicate stop effect");
        settle(owners, commands, observed);
        for (var owner : owners) {
            require(owner.report().phase() == Phase.INTERRUPTED && owner.report().authority() == Authority.FREE
                && owner.report().arrival().isEmpty(), "observed stop releases the individual authority");
        }
        require(observed.getFirst().time() == 1 && observed.get(1).time() == 1
            && (!held || observed.get(1).state().equals(current.get(1).state())), "common rest deadline and held body");
    }

    private static void settle(List<GroundExecution> owners, List<Command> commands, List<Observation> current) {
        for (int i = 0; i < owners.size(); ++i) {
            owners.get(i).acknowledge(receipt(commands.get(i), Disposition.APPLIED, Optional.of(current.get(i))));
        }
    }

    private static Observation begin(Observation before, Command command) {
        return new Observation(before.body(), before.source(), before.version() + 1, before.time(),
            before.state(), Optional.of(command.execution()));
    }

    private static Observation advance(GroundExecution owner, Command command, Observation before) {
        var samples = references(owner, command);
        double dt = command.end() - command.begin();
        double a = samples.begin().acceleration().x();
        double b = samples.end().acceleration().x();
        var p = before.state().position();
        var v = before.state().velocity();
        var position = new Vec3(p.x() + v.x() * dt + (2 * a + b) * dt * dt / 6, p.y(), p.z());
        var velocity = new Vec3(v.x() + (a + b) * dt / 2, v.y(), v.z());
        var state = new State(position, velocity, before.state().support(), before.state().hostState());
        return new Observation(before.body(), before.source(), before.version() + 1, before.time() + dt, state,
            command.finalAdvance() ? Optional.empty() : before.owner());
    }

    private static Receipt receipt(Command command, Disposition disposition, Optional<Observation> observed) {
        return new Receipt(command.execution(), command.sequence(), disposition, Issue.NONE, Status.READY, observed);
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}

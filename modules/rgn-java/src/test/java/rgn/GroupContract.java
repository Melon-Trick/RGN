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
    private static final Snapshot SNAPSHOT = new Snapshot(WORLD, new Revision(2, 1), new Revision(3, 1),
        new Bounds(new Vec3(-32, -32, -32), new Vec3(32, 32, 32)), 0, 0);
    private static final Separation SEPARATION = new Separation(2, 4, 1, .125);
    private static final Limits LIMITS = limits(65536, 1 << 18);

    private GroupContract() {}

    public static void main(String[] args) throws Exception {
        var planner = GroundPlanner.load(Path.of(args[0]));
        journey(planner, false);
        journey(planner, true);
        System.out.println("group Java: continuous proof, observed arrivals, receipts, external actors and quotas");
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

    private static void journey(GroundPlanner planner, boolean crossing) {
        var first = request(1, -2, 2, crossing ? 0 : -2);
        var second = request(2, 2, -2, crossing ? 0 : 2);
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

            for (int tick = 0; tick < 16; ++tick) {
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

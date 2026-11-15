// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.movement.Contact;
import rgn.movement.MovementValidator.Validation;
import rgn.movement.MovementValidator;
import rgn.movement.Observation;
import rgn.movement.SampledMovement;
import rgn.movement.SampledMovementStep;
import rgn.movement.State;
import rgn.movement.preparation.MovementPreparation;
import rgn.movement.preparation.PreparationLimits;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.search.SampledSearchRequest.Edge;
import rgn.navigation.search.SampledSearchRequest.Node;
import rgn.navigation.search.SampledSearchRequest;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;
import rgn.support.Status;

final class SampledSearchContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final Vec3 MOVING = new Vec3(1, 0, 0);
    private static final Revision WORLD = new Revision(1, 1);
    private static final Revision OWNER = new Revision(9, 1);
    private static final long BODY = 42;
    private static final List<State> STATES =
        List.of(state(ZERO, ZERO, 0), state(new Vec3(1, 2, 1), MOVING, 1),
                state(new Vec3(3, 2, 1), MOVING, 2), state(new Vec3(4, 0, 0), ZERO, 3));

    private SampledSearchContract() {}

    public static void main(String[] args) throws Exception {
        run(MovementPreparation.load(Path.of(args[0])));
        System.out.println("PASS sampled native search regression");
    }

    static void run(MovementPreparation planner) {
        var limits = limits(4096, 4096);
        var request = request(limits);
        try (var plan = planner.open(request, world(Status.COLLISION))) {
            require(plan.report().status() == Status.PLANNING, "search opens before callbacks");
            request.nodes().clear();
            request.moves().clear();
            finish(plan, Status.READY);
            require(plan.report().phases() == 3 && plan.report().cost() == 6, "same native detour");
            for (int index = 0; index < 3; ++index) {
                var phase = plan.phase(index).orElseThrow();
                require(phase.model().equals(new Revision(index + 4, 1)) &&
                            phase.initial().equals(STATES.get(index)) &&
                            phase.terminal().equals(STATES.get(index + 1)),
                        "phase identity and full junction");
            }
            settle(plan);
        }
        try (var plan = planner.open(request(limits), world(Status.MISSING_DATA))) {
            finish(plan, Status.MISSING_DATA);
            require(plan.phase(0).isEmpty(), "missing data cannot publish a phase");
        }
        var malformed = request(limits);
        malformed.nodes().set(1, new Node(state(STATES.get(1).position(), ZERO, 1),
                                          malformed.nodes().get(1).edges()));
        expectOpenFailure(planner, malformed, Status.INVALID);
        expectOpenFailure(planner, request(limits(1, 4096)), Status.MEMORY_LIMIT);
        expectOpenFailure(planner, request(limits(4096, 1)), Status.WORK_LIMIT);
        System.out.println(
            "PASS Java sampled search, owned arrays and validator, native receipts and limits");
    }

    static void settle(NavigationPlan plan) {
        var execution = plan.admit(OWNER);
        var observed = new Observation(BODY, WORLD, 1, 0, STATES.getFirst(), Optional.empty());
        for (int index = 0; index < 3; ++index) {
            var begin = execution.propose(observed, 1).command().orElseThrow();
            require(begin.kind() == (index == 0 ? CommandKind.BEGIN : CommandKind.TRANSITION),
                    "begin or transition on one authority");
            observed = new Observation(BODY, WORLD, observed.version() + 1, observed.time(),
                                       observed.state(), Optional.of(OWNER));
            execution.acknowledge(applied(begin.sequence(), observed));
            var command = execution.propose(observed, 1).command().orElseThrow();
            boolean finalAdvance = index == 2;
            require(command.kind() == CommandKind.ADVANCE && command.finalAdvance() == finalAdvance,
                    "sampled advance");
            observed = new Observation(BODY, WORLD, observed.version() + 1, observed.time() + 1,
                                       STATES.get(index + 1),
                                       finalAdvance ? Optional.empty() : Optional.of(OWNER));
            execution.acknowledge(applied(command.sequence(), observed));
        }
        var result = execution.report();
        require(result.phase() == Phase.COMPLETED &&
                    result.arrival().orElseThrow().equals(observed),
                "arrival only from final observed state");
    }

    private static Receipt applied(long sequence, Observation observed) {
        return new Receipt(OWNER, sequence, Disposition.APPLIED, Issue.NONE, Status.READY,
                           Optional.of(observed));
    }

    static MovementValidator world(Status direct) {
        return (body, phase, bounds, work) -> {
            require(body == BODY && phase.contact() == Contact.ENDPOINT_SUPPORT && work > 0,
                    "host validator arguments");
            boolean crosses =
                bounds.minimum().x() < 2 && bounds.maximum().x() > 2 && bounds.minimum().y() < 1;
            return new Validation(crosses ? direct : Status.READY, 1);
        };
    }

    static SampledSearchRequest request(SampledSearchRequest.Limits limits) {
        var nodes = new ArrayList<>(List.of(
            new Node(STATES.get(0), List.of(new Edge(3, 0), new Edge(1, 1))),
            new Node(STATES.get(1), List.of(new Edge(2, 2))),
            new Node(STATES.get(2), List.of(new Edge(3, 3))), new Node(STATES.get(3), List.of())));
        var moves = new ArrayList<>(
            List.of(move(3, 0, 3, 1), move(4, 0, 1, 2), move(5, 1, 2, 2), move(6, 2, 3, 2)));
        return new SampledSearchRequest(WORLD, new Revision(2, 1), BODY, ZERO, nodes, 0, 3, moves,
                                        SearchStrategy.DIJKSTRA,
                                        new PreparationSettings(0, 0, 0, 1), limits);
    }

    private static SampledMovement move(long id, int from, int target, double cost) {
        var start = STATES.get(from);
        var end = STATES.get(target);
        var a = start.position();
        var b = end.position();
        var sweep = new Bounds(new Vec3(a.x(), Math.min(a.y(), b.y()), Math.min(a.z(), b.z())),
                               new Vec3(b.x(), Math.max(a.y(), b.y()), Math.max(a.z(), b.z())));
        return new SampledMovement(new Revision(id, 1), start,
                                   List.of(new SampledMovementStep(end, sweep)),
                                   Contact.ENDPOINT_SUPPORT, cost, 0, 4096);
    }

    static SampledSearchRequest.Limits limits(long graphBytes, long work) {
        var sequence = new PreparationLimits(work, 32768, 4, 4, 4096, 4096, 4096, 4096);
        return new SampledSearchRequest.Limits(sequence, 4, graphBytes, 16, 32, 16384, 4096);
    }

    private static State state(Vec3 position, Vec3 velocity, long host) {
        return new State(position, velocity, OptionalLong.empty(), host);
    }

    static void finish(NavigationPlan plan, Status expected) {
        for (int slice = 0; slice < 8 && plan.report().status() == Status.PLANNING; ++slice) {
            plan.advance(1);
        }
        require(plan.report().status() == expected,
                "expected " + expected + ", got " + plan.report());
    }

    private static void expectOpenFailure(MovementPreparation planner, SampledSearchRequest request,
                                          Status expected) {
        try (var unexpected = planner.open(request, (body, phase, bounds, work) -> {
            throw new AssertionError("Invalid input reached its validator");
        })) {
            throw new AssertionError("Accepted " + unexpected.report());
        } catch (PlanningException error) {
            require(error.report().status() == expected, error.toString());
        }
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}

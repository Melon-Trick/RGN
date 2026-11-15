// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.AbstractList;
import java.util.List;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.jni.movement.NativeMovementPreparation;
import rgn.internal.jni.movement.NativeSampledSearch;
import rgn.internal.jni.navigation.plan.BoundPlan;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.MovementTrajectory;
import rgn.movement.MovementValidator;
import rgn.movement.SampledMovement;
import rgn.movement.preparation.PreparationLimits;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.search.SampledSearchRequest;
import rgn.navigation.search.SampledSearchRequest.Node;
import rgn.navigation.search.SampledSearchRequest.Edge;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Status;

/** Same finite host graph and public plan contract as C25; all calculations remain C++. */
public final class JniSampledSearchContract {
    private static final NativeMovementPreparation PREPARATION = new NativeMovementPreparation();
    private static final MovementValidator VALIDATOR =
        SampledSearchContract.world(Status.COLLISION);
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static SampledSearchRequest request() {
        return SampledSearchContract.request(SampledSearchContract.limits(4096, 100000));
    }
    private static SampledSearchRequest copy(SampledSearchRequest value, List<Node> nodes,
                                             List<SampledMovement> moves, int start, int goal,
                                             SearchStrategy strategy,
                                             SampledSearchRequest.Limits limits) {
        return new SampledSearchRequest(value.world(), value.request(), value.body(),
                                        value.gravity(), nodes, start, goal, moves, strategy,
                                        value.settings(), limits);
    }
    private static SampledSearchRequest bounds(SampledSearchRequest value, long inputBytes,
                                               long work) {
        var old = value.limits();
        var sequence = old.sequence();
        var changed = new PreparationLimits(work, inputBytes, sequence.movementChoices(),
                                            sequence.sequencePhases(), sequence.checkBytes(),
                                            sequence.sequenceScratchBytes(),
                                            sequence.sequenceBytes(), sequence.samplingBytes());
        return copy(value, value.nodes(), value.moves(), value.start(), value.goal(),
                    value.strategy(),
                    new SampledSearchRequest.Limits(changed, old.sourceStates(), old.sourceBytes(),
                                                    old.searchStates(), old.queueEntries(),
                                                    old.searchBytes(), old.pathBytes()));
    }
    private static PlanningException refused(Status status, Runnable action) {
        try {
            action.run();
        } catch (PlanningException failure) {
            require(failure.report().status() == status,
                    "expected " + status + ": " + failure.report());
            return failure;
        }
        throw new AssertionError("Expected " + status);
    }
    private static void composition() {
        for (var strategy : SearchStrategy.values()) {
            var input = request();
            var changed = copy(input, input.nodes(), input.moves(), input.start(), input.goal(),
                               strategy, input.limits());
            int[] callbacks = {0};
            try (var plan = PREPARATION.open(changed, (body, phase, sweep, work) -> {
                callbacks[0]++;
                return VALIDATOR.validate(body, phase, sweep, work);
            })) {
                require(plan.report().status() == Status.PLANNING && callbacks[0] == 0,
                        "open does not advance physical search");
                SampledSearchContract.finish(plan, Status.READY);
                require(plan.report().cost() == 6 && plan.report().phases() == 3 &&
                            callbacks[0] > 0,
                        "both integrated strategies use real feasible detour");
                require(BoundPlan.nativeValue(plan).report().snapshot().isPresent() &&
                            plan.preparation().isEmpty(),
                        "true search snapshot, no generic preparation report fabricated");
                for (int index = 0; index < 3; ++index) {
                    var phase = plan.phase(index).orElseThrow();
                    require(phase.initial().equals(input.nodes().get(index).state()) &&
                                phase.terminal().equals(input.nodes().get(index + 1).state()),
                            "full canonical states");
                }
            }
        }
    }
    private static void contracts() {
        var input = request();
        refused(Status.INVALID,
                ()
                    -> PREPARATION.open(copy(input, input.nodes(), input.moves(), -1, 3,
                                             input.strategy(), input.limits()),
                                        VALIDATOR));
        var nodes = new ArrayList<>(input.nodes());
        nodes.set(0, new Node(nodes.getFirst().state(), List.of(new Edge(90, 0))));
        refused(Status.INVALID,
                ()
                    -> PREPARATION.open(
                        copy(input, nodes, input.moves(), 0, 3, input.strategy(), input.limits()),
                        VALIDATOR));
        var cause = new IllegalStateException("finite native body query");
        try (var plan =
                 PREPARATION.open(request(), (body, phase, bounds, work) -> { throw cause; })) {
            require(refused(Status.CALLBACK_FAILURE, () -> plan.advance(1)).getCause() == cause,
                    "first cause identity");
        }
        try (var plan =
                 PREPARATION.open(request(), SampledSearchContract.world(Status.MISSING_DATA))) {
            SampledSearchContract.finish(plan, Status.MISSING_DATA);
            require(plan.phase(0).isEmpty(), "missing data does not publish a physical phase");
        }
    }
    private static void ownership() throws Exception {
        var input = request();
        var ticks = input.moves().stream().map(move -> new ArrayList<>(move.steps())).toList();
        var models = new ArrayList<SampledMovement>();
        for (int index = 0; index < input.moves().size(); ++index) {
            var move = input.moves().get(index);
            models.add(new SampledMovement(move.model(), move.initial(), ticks.get(index),
                                           move.contact(), move.cost(), move.priority(),
                                           move.maximumBytes()));
        }
        var changed = copy(input, input.nodes(), models, 0, 3, input.strategy(), input.limits());
        var borrowed = new AtomicReference<MovementTrajectory>();
        MovementValidator.WithTrajectory validator = (body, phase, sweep, path, work) -> {
            borrowed.set(path);
            refused(Status.REENTRANT, () -> PREPARATION.open(request(), VALIDATOR));
            return VALIDATOR.validate(body, phase, sweep, work);
        };
        try (var plan = PREPARATION.open(changed, validator)) {
            input.nodes().clear();
            models.clear();
            ticks.forEach(List::clear);
            SampledSearchContract.finish(plan, Status.READY);
            try {
                borrowed.get().sample(.5);
                throw new AssertionError("borrow escaped callback");
            } catch (IllegalStateException expected) {
            }
            var error = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    plan.report();
                } catch (Throwable failure) {
                    error.set(failure);
                }
            });
            thread.start();
            thread.join();
            require(error.get() instanceof PlanningException &&
                        ((PlanningException)error.get()).report().status() == Status.WRONG_THREAD,
                    "plan remains owner-thread confined");
            SampledSearchContract.settle(plan);
        }
    }
    private static void resources() {
        var input = request();
        long work;
        try (var plan = PREPARATION.open(input, VALIDATOR)) {
            SampledSearchContract.finish(plan, Status.READY);
            work = plan.report().work();
            require(BoundPlan.nativeValue(plan).report().peakBytes() > 0,
                    "shared root measures actual PMR");
        }
        try (var plan = PREPARATION.open(
                 bounds(input, input.limits().sequence().inputBytes(), work), VALIDATOR)) {
            SampledSearchContract.finish(plan, Status.READY);
        }
        try {
            try (var plan = PREPARATION.open(
                     bounds(input, input.limits().sequence().inputBytes(), work - 1), VALIDATOR)) {
                SampledSearchContract.finish(plan, Status.WORK_LIMIT);
            }
        } catch (PlanningException failure) {
            require(failure.report().status() == Status.WORK_LIMIT, "reduced grant refuses");
        }
        refused(Status.MEMORY_LIMIT, () -> PREPARATION.open(bounds(input, 1, 100000), VALIDATOR));
        var oversized = new AbstractList<Node>() {
            @Override
            public int size() {
                return Integer.MAX_VALUE;
            }
            @Override
            public Node get(int index) {
                throw new AssertionError("oversized graph traversed");
            }
        };
        refused(Status.MEMORY_LIMIT,
                ()
                    -> PREPARATION.open(copy(input, oversized, input.moves(), 0, 0,
                                             input.strategy(), input.limits()),
                                        VALIDATOR));
        var old = input.limits();
        refused(Status.MEMORY_LIMIT,
                ()
                    -> PREPARATION.open(
                        copy(input, input.nodes(), input.moves(), 0, 3, input.strategy(),
                             new SampledSearchRequest.Limits(old.sequence(), old.sourceStates(), 0,
                                                             old.searchStates(), old.queueEntries(),
                                                             old.searchBytes(), old.pathBytes())),
                        VALIDATOR));
        var controls = NativeSampledSearch.controls();
        require(controls.nodeBytes() > 0 && controls.edgeBytes() > 0 && controls.modelBytes() > 0 &&
                    controls.stepBytes() > 0,
                "controls derive real native roles");
    }
    private static void consumers() { SampledSearchContract.run(PREPARATION); }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        switch (args[1]) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException(args[1]);
        }
        System.out.println("JNI sampled search " + args[1] + ": OK");
    }
}

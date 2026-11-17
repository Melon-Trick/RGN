// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.AbstractList;
import java.util.ArrayList;
import java.util.List;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.jni.movement.NativeDeclaredPreparation;
import rgn.internal.jni.navigation.plan.BoundPlan;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.MovementTrajectory;
import rgn.movement.MovementValidator;
import rgn.movement.SampledMovement;
import rgn.movement.SampledMovementStep;
import rgn.movement.State;
import rgn.movement.preparation.MovementPreparation;
import rgn.movement.preparation.MovementSequenceRequest;
import rgn.movement.preparation.MovementSequenceRequest.Phase;
import rgn.movement.preparation.PreparationLimits;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.execution.MovementExecution;
import rgn.support.Revision;
import rgn.support.Status;

/** Compatibility arrays use the real common sequence owner and physical execution. */
public final class JniDeclaredPreparationContract {
    private static final long BYTES = 1 << 20, WORK = 1000000, BODY = 42;
    private static final Revision WORLD = new Revision(7, 1), REQUEST = new Revision(22, 1);
    private static final Vec3 ZERO = new Vec3(0, 0, 0), VELOCITY = new Vec3(1, 0, 0);
    private static final PreparationSettings SETTINGS =
        new PreparationSettings(1e-7, 1e-7, 1e-7, 1);
    private static MovementPreparation preparation;
    private static final MovementValidator VALIDATOR = (body, phase, bounds, available) -> {
        require(body == BODY && bounds.minimum().x() <= phase.initial().position().x() &&
                    bounds.maximum().x() >= phase.terminal().position().x(),
                "native bounds/body");
        return new MovementValidator.Validation(Status.READY, 0);
    };
    private static void require(boolean condition, String message) {
        if (!condition)
            throw new AssertionError(message);
    }
    private static PlanningException refused(Status status, Runnable action) {
        try {
            action.run();
        } catch (PlanningException error) {
            require(error.report().status() == status,
                    "expected " + status + ": " + error.report());
            return error;
        }
        throw new AssertionError("Expected " + status);
    }
    private static State state(double x) {
        return new State(new Vec3(x, 0, 0), VELOCITY, OptionalLong.empty(), 8);
    }
    private static CubicMovement cubic() {
        return new CubicMovement(new Revision(10, 1), 20, 100, 100, 10, 10, 1, 1, 0, 0,
                                 MovementMetric.SPATIAL, Contact.ENDPOINT_SUPPORT,
                                 EndpointSupport.FORBIDDEN);
    }
    private static PreparationLimits limits(long input, long scratch, long retained, long work) {
        return new PreparationLimits(work, input, 8, 8, BYTES, scratch, retained, BYTES);
    }
    private static MovementSequenceRequest request(List<CubicMovement> cubic,
                                                   List<SampledMovement> sampled,
                                                   List<Phase> phases, PreparationLimits limits) {
        return new MovementSequenceRequest(WORLD, REQUEST, BODY, ZERO, state(0), state(2), cubic,
                                           sampled, phases, SETTINGS, limits);
    }
    private static MovementSequenceRequest request(PreparationLimits limits) {
        return request(List.of(cubic()), List.of(),
                       List.of(new Phase(0, state(1), 1), new Phase(0, state(2), 1)), limits);
    }
    private static SampledMovement trace(double start, long identity) {
        return new SampledMovement(
            new Revision(identity, 1), state(start),
            List.of(new SampledMovementStep(
                state(start + 1), new Bounds(new Vec3(start, 0, 0), new Vec3(start + 1, 0, 0)))),
            Contact.ENDPOINT_SUPPORT, 1, 0, 4096);
    }
    private static NavigationPlan prepare(MovementSequenceRequest request) {
        return preparation.prepare(request, VALIDATOR);
    }
    private static void composition() {
        var limits = limits(BYTES, BYTES, BYTES, WORK);
        var cubic = new AbstractList<CubicMovement>() {
            @Override
            public int size() {
                return 1;
            }
            @Override
            public CubicMovement get(int index) {
                if (index != 0)
                    throw new IndexOutOfBoundsException();
                return cubic();
            }
            @Override
            public Object[] toArray() {
                throw new AssertionError("unbounded toArray");
            }
            @Override
            public <T> T[] toArray(T[] target) {
                throw new AssertionError("unbounded toArray");
            }
        };
        try (var plan = prepare(request(cubic, List.of(), request(limits).phases(), limits))) {
            require(plan.report().status() == Status.READY && plan.report().phases() == 2 &&
                        plan.report().duration() == 2 && plan.report().cost() == 2,
                    "cubic sequence");
            require(plan.preparation().isEmpty() &&
                        BoundPlan.nativeValue(plan).report().snapshot().isEmpty(),
                    "compatibility form retains no invented generic/search report");
        }
        try (var plan = prepare(
                 request(List.of(), List.of(trace(0, 20), trace(1, 21)),
                         List.of(new Phase(0, state(1), 1), new Phase(1, state(2), 1)), limits))) {
            require(plan.phase(0).orElseThrow().model().identity() == 20 &&
                        plan.phase(1).orElseThrow().model().identity() == 21,
                    "sampled-only identities");
        }
        try (var plan = prepare(
                 request(List.of(cubic()), List.of(trace(0, 20)),
                         List.of(new Phase(1, state(1), 1), new Phase(0, state(2), 1)), limits))) {
            require(plan.phase(0).orElseThrow().model().identity() == 20 &&
                        plan.phase(1).orElseThrow().model().identity() == 10 &&
                        plan.report().cost() == 2,
                    "mixed indices address cubic then sampled");
        }
        for (var endpoint : List.of(new Vec3(2, 0, 0), new Vec3(2, .25, 0), new Vec3(2, .25, .5))) {
            var terminal = new State(endpoint, VELOCITY, OptionalLong.empty(), 8);
            var input = new MovementSequenceRequest(
                WORLD, REQUEST, BODY, ZERO, state(0), terminal, List.of(cubic()),
                List.of(new Phase(0, terminal, 2)), SETTINGS, limits);
            try (var plan = prepare(input)) {
                require(plan.phase(0).orElseThrow().terminal().equals(terminal),
                        "all spatial dimensions preserved");
            }
        }
    }
    private static void contracts() {
        var limits = limits(BYTES, BYTES, BYTES, WORK);
        for (int index : List.of(-1, 1))
            refused(Status.INVALID,
                    ()
                        -> prepare(request(List.of(cubic()), List.of(),
                                           List.of(new Phase(index, state(2), 2)), limits)));
        var input = request(limits);
        refused(Status.COLLISION,
                ()
                    -> NativeDeclaredPreparation.prepare(
                        input,
                        (body, phase, bounds,
                         work) -> new MovementValidator.Validation(Status.COLLISION, 0)));
        var cause = new IllegalStateException("declared body validation");
        require(refused(Status.CALLBACK_FAILURE,
                        ()
                            -> NativeDeclaredPreparation.prepare(
                                input, (body, phase, bounds, work) -> { throw cause; }))
                        .getCause() == cause,
                "first cause identity");
        for (int role = 0; role < 3; ++role) {
            var malformed = new MovementSequenceRequest(
                role == 0 ? new Revision(0, 1) : WORLD, role == 1 ? new Revision(0, 1) : REQUEST,
                role == 2 ? 0 : BODY, ZERO, state(0), state(2), input.moves(), input.phases(),
                SETTINGS, limits);
            refused(Status.INVALID, () -> prepare(malformed));
        }
        var wrongDuration =
            request(List.of(), List.of(trace(0, 20)), List.of(new Phase(0, state(2), 2)), limits);
        refused(Status.REFUSED, () -> prepare(wrongDuration));
    }
    private static void ownership() throws Exception {
        var moves = new ArrayList<>(List.of(cubic()));
        var steps = new ArrayList<>(trace(0, 20).steps());
        var trace = new SampledMovement(new Revision(20, 1), state(0), steps,
                                        Contact.ENDPOINT_SUPPORT, 1, 0, 4096);
        var samples = new ArrayList<>(List.of(trace));
        var phases = new ArrayList<>(List.of(new Phase(1, state(1), 1), new Phase(0, state(2), 1)));
        var input = request(moves, samples, phases, limits(BYTES, BYTES, BYTES, WORK));
        try (var plan = prepare(input)) {
            moves.clear();
            samples.clear();
            phases.clear();
            steps.clear();
            require(plan.phase(0).orElseThrow().terminal().equals(state(1)),
                    "native copied trace and phases");
            var wrong = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    plan.report();
                } catch (Throwable error) {
                    wrong.set(error);
                }
            });
            thread.start();
            thread.join();
            require(wrong.get() instanceof PlanningException &&
                        ((PlanningException)wrong.get()).report().status() == Status.WRONG_THREAD,
                    "owner confinement");
            journey(plan);
        }
        var borrowed = new AtomicReference<MovementTrajectory>();
        MovementValidator.WithTrajectory validator = (body, phase, bounds, trajectory, work) -> {
            borrowed.set(trajectory);
            return VALIDATOR.validate(body, phase, bounds, work);
        };
        try (var plan = NativeDeclaredPreparation.prepare(
                 request(limits(BYTES, BYTES, BYTES, WORK)), validator)) {
            try {
                borrowed.get().sample(.5);
                throw new AssertionError("trajectory escaped");
            } catch (IllegalStateException expected) {
            }
            require(plan.report().status() == Status.READY, "plan survives expired callback view");
        }
    }
    private static void resources() {
        var controls = NativeDeclaredPreparation.controls();
        long cubicBytes = controls.cubicBytes() + 2 * controls.phaseBytes();
        long work;
        try (var plan = prepare(request(limits(cubicBytes, BYTES, BYTES, WORK)))) {
            work = plan.report().work();
        }
        try (var plan = prepare(request(limits(cubicBytes, BYTES, BYTES, work)))) {
            require(plan.report().status() == Status.READY, "exact work/input caps");
        }
        refused(Status.MEMORY_LIMIT,
                () -> prepare(request(limits(cubicBytes - 1, BYTES, BYTES, WORK))));
        refused(Status.WORK_LIMIT,
                () -> prepare(request(limits(cubicBytes, BYTES, BYTES, work - 1))));
        refused(Status.MEMORY_LIMIT, () -> prepare(request(limits(BYTES, 0, BYTES, WORK))));
        refused(Status.MEMORY_LIMIT, () -> prepare(request(limits(BYTES, BYTES, 0, WORK))));
        long mixedBytes = controls.cubicBytes() + controls.sampledBytes() + controls.stepBytes() +
                          2 * controls.phaseBytes() + 4096;
        var input = trace(0, 20);
        var priced = new SampledMovement(input.model(), input.initial(), input.steps(),
                                         input.contact(), 3, input.priority(), input.maximumBytes());
        var phases = List.of(new Phase(1, state(1), 1), new Phase(0, state(2), 1));
        var moves = List.of(cubic());
        var traces = List.of(priced);
        long exactWork;
        try (var plan = prepare(request(moves, traces, phases,
                                        limits(mixedBytes, BYTES, BYTES, WORK)))) {
            exactWork = plan.report().work();
        }
        try (var plan = prepare(request(moves, traces, phases,
                                        limits(mixedBytes, BYTES, BYTES, exactWork)))) {
            require(plan.report().work() == exactWork && plan.report().cost() == 4 &&
                        plan.phase(0).orElseThrow().cost() == 3 &&
                        plan.phase(1).orElseThrow().cost() == 1,
                    "mixed phase costs retained under the exact input and work caps");
        }
        var validations = new AtomicInteger();
        MovementValidator validator = (body, phase, bounds, available) -> {
            validations.incrementAndGet();
            return VALIDATOR.validate(body, phase, bounds, available);
        };
        refused(Status.MEMORY_LIMIT, () -> preparation.prepare(
                    request(moves, traces, phases, limits(mixedBytes - 1, BYTES, BYTES, WORK)),
                    validator));
        require(validations.get() == 0, "short trace allowance refused before validation");
        refused(Status.WORK_LIMIT, () -> prepare(request(moves, traces, phases,
                                                        limits(mixedBytes, BYTES, BYTES, exactWork - 1))));
        var zeroChoices = new PreparationLimits(WORK, BYTES, 0, 2, BYTES, BYTES, BYTES, BYTES);
        refused(Status.MEMORY_LIMIT, () -> prepare(request(zeroChoices)));
    }
    private static void journey(NavigationPlan plan) {
        var execution = plan.admit(new Revision(40, 1));
        var driver = new ExecutionDriver(BODY, WORLD, state(0));
        var pending = execution.propose(driver.current, 1).command().orElseThrow();
        try {
            plan.close();
            throw new AssertionError("pending authority closed");
        } catch (IllegalStateException expected) {
        }
        require(execution.report().pendingSequence() == pending.sequence(),
                "failed close preserves command");
        execution.acknowledge(
            driver.apply(pending, ExecutionDriver.references(execution, pending)));
        for (int iteration = 0;
             iteration < 16 && execution.report().phase() != MovementExecution.Phase.COMPLETED;
             ++iteration) {
            var command = execution.propose(driver.current, 1).command().orElseThrow();
            execution.acknowledge(
                driver.apply(command, ExecutionDriver.references(execution, command)));
        }
        var observed = driver.current.state();
        var expected = state(2);
        require(
            execution.report().phase() == MovementExecution.Phase.COMPLETED &&
                driver.effects == 4 && driver.current.owner().isEmpty() &&
                distance(observed.position(), expected.position()) <= SETTINGS.positionError() &&
                distance(observed.velocity(), expected.velocity()) <= SETTINGS.velocityError() &&
                observed.support().equals(expected.support()) &&
                observed.hostState() == expected.hostState(),
            "real commands and observed receipts: " + execution.report() +
                "; effects=" + driver.effects + "; observation=" + driver.current);
    }
    private static double distance(Vec3 first, Vec3 second) {
        return Math.hypot(Math.hypot(first.x() - second.x(), first.y() - second.y()),
                          first.z() - second.z());
    }
    private static void consumers() {
        var limits = limits(BYTES, BYTES, BYTES, WORK);
        try (var plan = prepare(request(limits))) {
            journey(plan);
        }
        try (var plan = prepare(
                 request(List.of(cubic()), List.of(trace(0, 20)),
                         List.of(new Phase(1, state(1), 1), new Phase(0, state(2), 1)), limits))) {
            journey(plan);
        }
    }
    public static void main(String[] args) throws Exception {
        preparation = MovementPreparation.load(Path.of(args[0]));
        switch (args[1]) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException(args[1]);
        }
        System.out.println("JNI declared preparation " + args[1] + ": OK");
    }
}
